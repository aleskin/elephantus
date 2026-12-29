#include "core/minigames/chase/maze/maze.hpp"

#include <algorithm>
#include <stdexcept>

namespace ce::core::chase
{

Cell next_cell(Cell cell, Direction direction)
{
    switch (direction)
    {
    case Direction::Up:
        return {cell.x, cell.y - 1};
    case Direction::Down:
        return {cell.x, cell.y + 1};
    case Direction::Left:
        return {cell.x - 1, cell.y};
    case Direction::Right:
        return {cell.x + 1, cell.y};
    }
    return cell;
}

Direction opposite(Direction direction)
{
    switch (direction)
    {
    case Direction::Up:
        return Direction::Down;
    case Direction::Down:
        return Direction::Up;
    case Direction::Left:
        return Direction::Right;
    case Direction::Right:
        return Direction::Left;
    }
    return direction;
}

Dice::Dice(std::uint64_t seed)
    : state_(seed)
{
}

int Dice::roll(int count)
{
    return std::min(count - 1, static_cast<int>(share() * count));
}

double Dice::share()
{
    // SplitMix64.
    state_ += 0x9E3779B97F4A7C15ull;
    std::uint64_t value = state_;
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
    value ^= value >> 31;
    return static_cast<double>(value >> 11) / 9007199254740992.0;
}

Maze::Maze(std::vector<std::string_view> rows)
    : width_(rows.empty() ? 0 : static_cast<int>(rows.front().size()))
    , height_(static_cast<int>(rows.size()))
{
    for (const std::string_view row : rows)
    {
        if (static_cast<int>(row.size()) != width_)
        {
            throw std::invalid_argument("maze rows of different length");
        }
        for (const char c : row)
        {
            walls_.push_back(c == '#');
        }
    }
}

Maze::Maze(int width, int height, double openings, Dice& dice)
    : width_(width)
    , height_(height)
{
    if (width < 5 || height < 5 || width % 2 == 0 || height % 2 == 0)
    {
        throw std::invalid_argument("a maze is odd in both sizes, from 5 cells");
    }
    walls_.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), true);
    // A walk that turns back where it cannot go on reaches every crossing.
    std::vector<Cell> path{{1, 1}};
    open(path.front());
    while (!path.empty())
    {
        const Cell here = path.back();
        std::vector<Direction> ways;
        for (const Direction direction : directions)
        {
            const Cell between = next_cell(here, direction);
            const Cell there = next_cell(between, direction);
            if (!(there.x < 0 || there.y < 0 || there.x >= width_ || there.y >= height_) &&
                wall(there))
            {
                ways.push_back(direction);
            }
        }
        if (ways.empty())
        {
            path.pop_back();
            continue;
        }
        const Direction way =
            ways[static_cast<std::size_t>(dice.roll(static_cast<int>(ways.size())))];
        const Cell between = next_cell(here, way);
        open(between);
        open(next_cell(between, way));
        path.push_back(next_cell(between, way));
    }
    // No dead ends, and some more ways around.
    const auto inside = [this](Cell cell)
    {
        return cell.x > 0 && cell.y > 0 && cell.x < width_ - 1 && cell.y < height_ - 1;
    };
    for (int y = 1; y < height_; y += 2)
    {
        for (int x = 1; x < width_; x += 2)
        {
            while (ways_out({x, y}) < 2)
            {
                const Cell way =
                    next_cell({x, y}, directions[static_cast<std::size_t>(dice.roll(4))]);
                if (inside(way))
                {
                    open(way);
                }
            }
        }
    }
    for (int y = 1; y < height_ - 1; ++y)
    {
        for (int x = 1; x < width_ - 1; ++x)
        {
            if (x % 2 != y % 2 && wall({x, y}) && dice.share() < openings)
            {
                open({x, y});
            }
        }
    }
}

int Maze::width() const
{
    return width_;
}

int Maze::height() const
{
    return height_;
}

bool Maze::wall(Cell cell) const
{
    return cell.x < 0 || cell.y < 0 || cell.x >= width_ || cell.y >= height_ || walls_[index(cell)];
}

std::vector<int> Maze::distances(Cell from, const std::vector<bool>& blocked) const
{
    std::vector<int> steps(walls_.size(), -1);
    std::vector<Cell> queue{from};
    steps[index(from)] = 0;
    for (std::size_t i = 0; i < queue.size(); ++i)
    {
        for (const Direction direction : directions)
        {
            const Cell there = next_cell(queue[i], direction);
            if (wall(there) || steps[index(there)] >= 0 ||
                (!blocked.empty() && blocked[index(there)]))
            {
                continue;
            }
            steps[index(there)] = steps[index(queue[i])] + 1;
            queue.push_back(there);
        }
    }
    return steps;
}

std::size_t Maze::index(Cell cell) const
{
    return static_cast<std::size_t>(cell.y) * static_cast<std::size_t>(width_) +
           static_cast<std::size_t>(cell.x);
}

int Maze::ways_out(Cell cell) const
{
    return static_cast<int>(std::count_if(directions.begin(), directions.end(),
                                          [this, cell](Direction direction)
                                          {
                                              return !wall(next_cell(cell, direction));
                                          }));
}

void Maze::open(Cell cell)
{
    walls_[index(cell)] = false;
}

} // namespace ce::core::chase
