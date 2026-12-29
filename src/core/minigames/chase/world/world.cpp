#include "core/minigames/chase/world/world.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

namespace ce::core::chase
{

namespace
{

int whole(double number)
{
    return static_cast<int>(std::lround(number));
}

Walker standing(Cell cell)
{
    return {cell, cell, 0.0};
}

} // namespace

Point point_of(const Walker& walker)
{
    const double way = std::min(1.0, walker.way);
    return {walker.from.x + (walker.to.x - walker.from.x) * way,
            walker.from.y + (walker.to.y - walker.from.y) * way};
}

World::World(const Tunables& tunables, std::uint64_t seed)
    : tunables_(tunables)
    , dice_(seed)
    , maze_(tunables.width, tunables.height, tunables.openings, dice_)
    , fruit_in_(tunables.fruit_every)
    , time_left_(tunables.round_time)
    , lives_(whole(tunables.lives))
{
    parrot_ = standing({maze_.width() - 2, dice_.roll(maze_.height() / 2) * 2 + 1});
    put_snake_far();
}

World::World(const Tunables& tunables, Maze maze, Cell snake, Direction heading, Cell parrot)
    : tunables_(tunables)
    , dice_(1)
    , maze_(std::move(maze))
    , parrot_(standing(parrot))
    , fruit_in_(tunables.fruit_every)
    , time_left_(tunables.round_time)
    , lives_(whole(tunables.lives))
{
    put_snake(snake, heading);
}

std::vector<Event> World::step(std::optional<Direction> snake, std::optional<Direction> parrot,
                               double dt)
{
    std::vector<Event> events;
    if (winner_ != Winner::Nobody)
    {
        return events;
    }
    time_left_ = std::max(0.0, time_left_ - dt);
    if (time_left_ <= 0.0)
    {
        win(Winner::Parrot, Event::TimeUp, events);
        return events;
    }
    move_parrot(parrot, dt);
    if (parrot_.from.x != parrot_.to.x)
    {
        parrot_looks_left_ = parrot_.to.x < parrot_.from.x;
    }
    if (snake)
    {
        wanted_ = snake;
    }
    if (rest_ > 0.0)
    {
        rest_ = std::max(0.0, rest_ - dt);
    }
    else
    {
        move_snake(dt, events);
    }
    if (winner_ != Winner::Nobody)
    {
        return events;
    }
    drop_fruit(dt, events);
    const Point head = point_of(head_);
    const Point bird = point_of(parrot_);
    if (rest_ <= 0.0 && std::hypot(head.x - bird.x, head.y - bird.y) < tunables_.hug_reach)
    {
        win(Winner::Snake, Event::Hugged, events);
    }
    return events;
}

const Tunables& World::tunables() const
{
    return tunables_;
}

const Maze& World::maze() const
{
    return maze_;
}

const Walker& World::head() const
{
    return head_;
}

Direction World::heading() const
{
    return heading_;
}

const std::deque<Cell>& World::body() const
{
    return body_;
}

bool World::grew() const
{
    return grew_;
}

const Walker& World::parrot() const
{
    return parrot_;
}

bool World::parrot_looks_left() const
{
    return parrot_looks_left_;
}

const std::vector<Cell>& World::fruits() const
{
    return fruits_;
}

double World::time_left() const
{
    return time_left_;
}

double World::resting() const
{
    return rest_;
}

int World::lives() const
{
    return lives_;
}

Winner World::winner() const
{
    return winner_;
}

void World::put_snake(Cell cell, Direction heading)
{
    // On the cell already: the first step leads to the next one.
    head_ = {cell, cell, 1.0};
    heading_ = heading;
    wanted_.reset();
    body_.assign(1, cell);
    to_grow_ = whole(tunables_.start_length) - 1;
    grew_ = false;
    stuck_ = 0.0;
}

void World::put_snake_far()
{
    const std::vector<int> steps = maze_.distances(parrot_.to);
    const int farthest = *std::max_element(steps.begin(), steps.end());
    std::vector<Cell> places;
    for (int y = 1; y < maze_.height(); y += 2)
    {
        for (int x = 1; x < maze_.width(); x += 2)
        {
            const bool fruit_there =
                std::find(fruits_.begin(), fruits_.end(), Cell{x, y}) != fruits_.end();
            if (steps[maze_.index({x, y})] * 4 >= farthest * 3 && !fruit_there)
            {
                places.push_back({x, y});
            }
        }
    }
    // A maze for tests may have none at the crossings: she stays where she was.
    const Cell cell =
        places.empty()
            ? body_.back()
            : places[static_cast<std::size_t>(dice_.roll(static_cast<int>(places.size())))];
    Direction heading = Direction::Right;
    for (const Direction direction : directions)
    {
        if (!maze_.wall(next_cell(cell, direction)))
        {
            heading = direction;
        }
    }
    put_snake(cell, heading);
}

void World::move_snake(double dt, std::vector<Event>& events)
{
    head_.way += tunables_.snake_speed * dt;
    if (head_.way >= 0.5)
    {
        eat_fruit(events);
    }
    if (head_.way < 1.0)
    {
        return;
    }
    if (wanted_ && !stops_snake(next_cell(head_.to, *wanted_)))
    {
        heading_ = *wanted_;
    }
    const Cell next = next_cell(head_.to, heading_);
    if (stops_snake(next))
    {
        head_.way = 1.0;
        stuck_ += dt;
        if (stuck_ <= tunables_.bump_grace)
        {
            return;
        }
        events.push_back(Event::Bumped);
        --lives_;
        if (lives_ <= 0)
        {
            win(Winner::Parrot, Event::NoLives, events);
            return;
        }
        put_snake_far();
        rest_ = tunables_.rest_time;
        return;
    }
    stuck_ = 0.0;
    head_ = {head_.to, next, std::min(head_.way - 1.0, 0.99)};
    body_.push_front(next);
    grew_ = to_grow_ > 0;
    if (grew_)
    {
        --to_grow_;
    }
    else
    {
        body_.pop_back();
    }
}

void World::eat_fruit(std::vector<Event>& events)
{
    if (std::erase(fruits_, head_.to) == 0)
    {
        return;
    }
    events.push_back(Event::FruitEaten);
    const int room = whole(tunables_.max_length) - static_cast<int>(body_.size()) - to_grow_;
    to_grow_ += std::clamp(whole(tunables_.growth), 0, std::max(0, room));
}

void World::move_parrot(std::optional<Direction> held, double dt)
{
    double step = tunables_.parrot_speed * dt;
    if (!(parrot_.from == parrot_.to))
    {
        // He may turn back halfway - unless the snake lies there by now.
        if (held && next_cell(parrot_.to, *held) == parrot_.from && !snake_lies_in(parrot_.from))
        {
            std::swap(parrot_.from, parrot_.to);
            parrot_.way = 1.0 - parrot_.way;
        }
        parrot_.way += step;
        if (parrot_.way < 1.0)
        {
            return;
        }
        step = std::min(parrot_.way - 1.0, 0.99);
        parrot_ = standing(parrot_.to);
    }
    if (!held)
    {
        return;
    }
    const Cell next = next_cell(parrot_.to, *held);
    if (maze_.wall(next) || snake_lies_in(next))
    {
        return;
    }
    parrot_ = {parrot_.to, next, std::min(step, 0.99)};
}

void World::drop_fruit(double dt, std::vector<Event>& events)
{
    fruit_in_ -= dt;
    if (fruit_in_ > 0.0)
    {
        return;
    }
    fruit_in_ += tunables_.fruit_every;
    const Cell cell = parrot_.from;
    if (static_cast<int>(fruits_.size()) < whole(tunables_.max_fruits) && !snake_lies_in(cell) &&
        std::find(fruits_.begin(), fruits_.end(), cell) == fruits_.end())
    {
        fruits_.push_back(cell);
        events.push_back(Event::FruitDropped);
    }
}

bool World::snake_lies_in(Cell cell) const
{
    return std::find(body_.begin(), body_.end(), cell) != body_.end();
}

bool World::stops_snake(Cell cell) const
{
    // The tail moves out of its cell in the same step, unless she is growing.
    const auto end = to_grow_ > 0 ? body_.end() : std::prev(body_.end());
    return maze_.wall(cell) || std::find(body_.begin(), end, cell) != end;
}

void World::win(Winner winner, Event event, std::vector<Event>& events)
{
    winner_ = winner;
    events.push_back(event);
}

} // namespace ce::core::chase
