#include "bots.hpp"

#include <algorithm>
#include <cmath>

namespace ce::core::chase::bots
{

namespace
{

constexpr double dt = 1.0 / 120.0;

Cell cell_at(const Maze& maze, std::size_t index)
{
    const auto width = static_cast<std::size_t>(maze.width());
    return {static_cast<int>(index % width), static_cast<int>(index / width)};
}

// The cells the snake lies in, but for her last `without_tail`.
std::vector<bool> body_cells(const World& world, std::size_t without_tail)
{
    const Maze& maze = world.maze();
    std::vector<bool> cells(static_cast<std::size_t>(maze.width() * maze.height()));
    for (std::size_t i = 0; i + without_tail < world.body().size(); ++i)
    {
        cells[maze.index(world.body()[i])] = true;
    }
    return cells;
}

} // namespace

PerfectChase::PerfectChase(const Maze& maze)
    : maze_(maze)
    , cells_(static_cast<std::size_t>(maze.width() * maze.height()))
    , neighbours_(cells_, {-1, -1, -1, -1})
    , moves_(cells_ * directions.size() * cells_, never)
{
    std::vector<std::size_t> open;
    for (std::size_t i = 0; i < cells_; ++i)
    {
        const Cell cell = cell_at(maze, i);
        if (maze.wall(cell))
        {
            continue;
        }
        open.push_back(i);
        for (const Direction direction : directions)
        {
            const Cell there = next_cell(cell, direction);
            if (!maze.wall(there))
            {
                neighbours_[i][static_cast<std::size_t>(direction)] =
                    static_cast<int>(maze.index(there));
            }
        }
    }
    for (int move = 1; move <= longest; ++move)
    {
        const std::vector<unsigned char> known = moves_;
        for (const std::size_t head : open)
        {
            for (std::size_t heading = 0; heading < directions.size(); ++heading)
            {
                for (const std::size_t parrot : open)
                {
                    unsigned char& moves = moves_[state(head, heading, parrot)];
                    if (moves == never && caught_whatever_he_does(known, head, heading, parrot))
                    {
                        moves = static_cast<unsigned char>(move);
                    }
                }
            }
        }
        if (moves_ == known)
        {
            break;
        }
    }
}

int PerfectChase::moves(Cell head, Direction heading, Cell parrot) const
{
    return moves_[state(maze_.index(head), static_cast<std::size_t>(heading), maze_.index(parrot))];
}

std::size_t PerfectChase::state(std::size_t head, std::size_t heading, std::size_t parrot) const
{
    return (head * directions.size() + heading) * cells_ + parrot;
}

bool PerfectChase::caught_whatever_he_does(const std::vector<unsigned char>& known,
                                           std::size_t head, std::size_t heading,
                                           std::size_t parrot) const
{
    for (const Direction direction : directions)
    {
        const auto turn = static_cast<std::size_t>(direction);
        if (direction == opposite(directions[heading]) || neighbours_[head][turn] < 0)
        {
            continue;
        }
        const auto next = static_cast<std::size_t>(neighbours_[head][turn]);
        if (next == parrot)
        {
            return true;
        }
        const bool caught =
            known[state(next, turn, parrot)] != never &&
            std::all_of(neighbours_[parrot].begin(), neighbours_[parrot].end(),
                        [&](int way)
                        {
                            return way < 0 || static_cast<std::size_t>(way) == next ||
                                   known[state(next, turn, static_cast<std::size_t>(way))] != never;
                        });
        if (caught)
        {
            return true;
        }
    }
    return false;
}

SnakeBot::SnakeBot(const PerfectChase& chase, Skill skill, std::uint64_t seed)
    : chase_(chase)
    , skill_(skill)
    , dice_(seed)
    , eye_(skill.reaction)
{
}

std::optional<Direction> SnakeBot::think(const World& world, double dt)
{
    const Cell parrot = eye_.look(world.parrot().to, dt);
    if (next_)
    {
        press_in_ -= dt;
        if (press_in_ <= 0.0)
        {
            held_ = next_;
            next_.reset();
        }
    }
    // She stands at a hedge or lies after a bump: he looks around and thinks again.
    const bool stands = world.head().way >= 1.0;
    stood_for_ = stands ? stood_for_ + dt : 0.0;
    const bool noticed = stood_for_ > skill_.reaction && !next_;
    if (thought_at_ == world.head().to && !noticed)
    {
        return held_;
    }
    thought_at_ = world.head().to;
    stood_for_ = 0.0;
    if (dice_.share() < skill_.slip)
    {
        return held_;
    }
    if (const std::optional<Direction> turn = best_turn(world, parrot))
    {
        next_ = turn;
        press_in_ = skill_.reaction * 0.5 * (0.5 + dice_.share());
    }
    return held_;
}

std::optional<Direction> SnakeBot::best_turn(const World& world, Cell parrot)
{
    const Maze& maze = world.maze();
    const Cell head = world.head().to;
    std::vector<bool> body = body_cells(world, 1);
    body[maze.index(head)] = false;
    const std::vector<int> to_parrot = maze.distances(parrot, body);
    const bool hungry = static_cast<double>(world.body().size()) < world.tunables().max_length;
    std::optional<Direction> best;
    double best_cost = 0.0;
    for (const Direction direction : directions)
    {
        const Cell cell = next_cell(head, direction);
        if (maze.wall(cell) || body[maze.index(cell)])
        {
            continue;
        }
        const int moves = chase_.moves(cell, direction, parrot);
        const int steps = to_parrot[maze.index(cell)];
        double cost = steps < 0 ? 60.0 : steps;
        if (cell == parrot)
        {
            cost = -200.0; // the hug
        }
        else if (moves != PerfectChase::never)
        {
            cost = moves - 100.0;
        }
        const std::vector<int> room = maze.distances(cell, body);
        const auto free = std::count_if(room.begin(), room.end(),
                                        [](int step)
                                        {
                                            return step >= 0;
                                        });
        if (free < static_cast<std::ptrdiff_t>(world.body().size()) + 3)
        {
            cost += 5000.0; // she would lock herself in
        }
        if (cell != parrot && moves == PerfectChase::never && hungry)
        {
            for (const Cell fruit : world.fruits())
            {
                const int away = room[maze.index(fruit)];
                cost -= away >= 0 ? std::max(0, 6 - away) : 0;
            }
        }
        cost += dice_.share() * 0.5;
        if (!best || cost < best_cost)
        {
            best = direction;
            best_cost = cost;
        }
    }
    return best;
}

ParrotBot::ParrotBot(const PerfectChase& chase, Skill skill, std::uint64_t seed)
    : chase_(chase)
    , skill_(skill)
    , dice_(seed)
    , eye_(skill.reaction)
{
}

std::optional<Direction> ParrotBot::think(const World& world, double dt)
{
    const Snake snake = eye_.look({world.head().to, world.heading(), body_cells(world, 0)}, dt);
    think_in_ -= dt;
    if (thought_at_ != world.parrot().to)
    {
        thought_at_ = world.parrot().to;
        think_in_ = std::min(think_in_, skill_.reaction * 0.25 * (0.5 + dice_.share()));
    }
    if (think_in_ > 0.0)
    {
        return held_;
    }
    think_in_ = std::max(0.05, skill_.reaction * 0.6);
    if (dice_.share() >= skill_.slip)
    {
        held_ = best_way(world, snake);
    }
    return held_;
}

std::optional<Direction> ParrotBot::best_way(const World& world, const Snake& snake)
{
    const Maze& maze = world.maze();
    const Cell here = world.parrot().to;
    const std::vector<bool>& body = snake.body;
    const std::vector<int> from_snake = maze.distances(snake.head, body);
    const auto safety = [&](Cell cell)
    {
        const int moves = chase_.moves(snake.head, snake.heading, cell);
        const int steps = from_snake[maze.index(cell)];
        const auto exits = std::count_if(directions.begin(), directions.end(),
                                         [&](Direction direction)
                                         {
                                             const Cell way = next_cell(cell, direction);
                                             return !maze.wall(way) && !body[maze.index(way)];
                                         });
        double value = moves == PerfectChase::never ? 100.0 : moves;
        value += std::min(steps < 0 ? 40.0 : steps, 12.0);
        value += exits < 2 ? -30.0 : 0.0;
        value += exits > 2 ? 1.0 : 0.0;
        return value;
    };
    std::optional<Direction> best;
    double best_value = safety(here) - 0.5;
    for (const Direction direction : directions)
    {
        const Cell cell = next_cell(here, direction);
        if (maze.wall(cell) || body[maze.index(cell)])
        {
            continue;
        }
        const double value = safety(cell) + dice_.share() * 0.3;
        if (value > best_value)
        {
            best = direction;
            best_value = value;
        }
    }
    return best;
}

double Tally::snake_share() const
{
    return static_cast<double>(snake_wins) / rounds;
}

double Tally::mean_seconds() const
{
    return seconds / rounds;
}

Tally play(const Tunables& tunables, Skill snake, Skill parrot, int rounds)
{
    Tally tally;
    for (int i = 0; i < rounds; ++i)
    {
        const auto seed = static_cast<std::uint64_t>(i) * 3 + 1;
        World world{tunables, seed};
        const PerfectChase chase{world.maze()};
        SnakeBot snake_bot{chase, snake, seed + 1};
        ParrotBot parrot_bot{chase, parrot, seed + 2};
        while (world.winner() == Winner::Nobody)
        {
            const std::optional<Direction> turn = snake_bot.think(world, dt);
            world.step(turn, parrot_bot.think(world, dt), dt);
        }
        ++tally.rounds;
        tally.snake_wins += world.winner() == Winner::Snake ? 1 : 0;
        tally.seconds += tunables.round_time - world.time_left();
    }
    return tally;
}

} // namespace ce::core::chase::bots
