#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace ce::core::chase
{

struct Cell
{
    int x = 0;
    int y = 0;

    bool operator==(const Cell&) const = default;
};

enum class Direction
{
    Up,
    Down,
    Left,
    Right,
};

inline constexpr std::array<Direction, 4> directions = {Direction::Up, Direction::Down,
                                                        Direction::Left, Direction::Right};

Cell next_cell(Cell cell, Direction direction);
Direction opposite(Direction direction);

// Random numbers that are the same on every machine: the same seed gives the same round.
class Dice
{
public:
    explicit Dice(std::uint64_t seed);
    // 0 .. count - 1
    int roll(int count);
    // 0 .. 1
    double share();

private:
    std::uint64_t state_;
};

// Corridors one cell wide between hedges, every crossing at odd coordinates; (0, 0) is the top
// left corner, y goes down. The outer edge is a hedge all around.
class Maze
{
public:
    // From rows of text, '#' is a hedge; for tests.
    explicit Maze(std::vector<std::string_view> rows);
    // A random maze without a dead end; `openings` - the share of the other hedges taken away,
    // the more the easier to run around. Width and height are odd.
    Maze(int width, int height, double openings, Dice& dice);

    int width() const;
    int height() const;
    bool wall(Cell cell) const;
    // Steps from `from` to every cell, -1 where there is no way; cells in `blocked` are hedges.
    std::vector<int> distances(Cell from, const std::vector<bool>& blocked = {}) const;
    std::size_t index(Cell cell) const;

private:
    int ways_out(Cell cell) const;
    void open(Cell cell);

    int width_;
    int height_;
    std::vector<bool> walls_;
};

} // namespace ce::core::chase
