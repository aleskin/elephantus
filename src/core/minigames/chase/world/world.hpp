#pragma once

#include "core/minigames/chase/maze/maze.hpp"
#include "core/minigames/chase/settings/tunables.hpp"

#include <cstdint>
#include <deque>
#include <optional>
#include <vector>

namespace ce::core::chase
{

enum class Winner
{
    Nobody, // the round goes on
    Snake,
    Parrot,
};

enum class Event
{
    FruitDropped,
    FruitEaten,
    Bumped,  // the snake ran into a hedge or into itself: a life less
    Hugged,  // the snake caught the parrot and has won
    TimeUp,  // the parrot was not caught and has won
    NoLives, // the snake is out of lives, the parrot has won
};

// Somebody going from cell to cell.
struct Walker
{
    Cell from;
    Cell to;
    double way = 0.0; // 0 - on `from`, 1 - on `to`
};

// A point of the maze in cells, for the distance and the picture.
struct Point
{
    double x = 0.0;
    double y = 0.0;
};

Point point_of(const Walker& walker);

// One round of "The snake and the parrot: the chase" (SPEC.md, CEL-00059). The kind snake
// crawls all the time and only turns; she catches the naughty parrot to hug him.
class World
{
public:
    // The same seed - the same maze and places. Throws std::invalid_argument for a maze of a
    // wrong size.
    World(const Tunables& tunables, std::uint64_t seed);
    // For tests: this maze, the snake and the parrot in these cells.
    World(const Tunables& tunables, Maze maze, Cell snake, Direction heading, Cell parrot);

    // The way each player holds now. The snake remembers hers until she can turn there; the
    // parrot stands still without one. Nothing happens once there is a winner.
    std::vector<Event> step(std::optional<Direction> snake, std::optional<Direction> parrot,
                            double dt);

    const Tunables& tunables() const;
    const Maze& maze() const;
    const Walker& head() const;
    Direction heading() const;
    // The cells the snake lies in, the one the head goes to first.
    const std::deque<Cell>& body() const;
    // She got longer with the last step: her tail stays in its cell while the head moves on.
    bool grew() const;
    const Walker& parrot() const;
    // Where he looks: he keeps it while he stands or goes up and down.
    bool parrot_looks_left() const;
    const std::vector<Cell>& fruits() const;
    double time_left() const;
    // Seconds the snake still lies after a bump; she does not hug then.
    double resting() const;
    int lives() const;
    Winner winner() const;

private:
    void put_snake(Cell cell, Direction heading);
    // A crossing far from the parrot, without a fruit.
    void put_snake_far();
    void move_snake(double dt, std::vector<Event>& events);
    // The fruit in the cell the head goes to, when the head is there.
    void eat_fruit(std::vector<Event>& events);
    void move_parrot(std::optional<Direction> held, double dt);
    void drop_fruit(double dt, std::vector<Event>& events);
    bool snake_lies_in(Cell cell) const;
    bool stops_snake(Cell cell) const;
    void win(Winner winner, Event event, std::vector<Event>& events);

    Tunables tunables_;
    Dice dice_;
    Maze maze_;
    Walker head_;
    Direction heading_ = Direction::Right;
    std::optional<Direction> wanted_;
    std::deque<Cell> body_;
    int to_grow_ = 0;
    bool grew_ = false;
    double stuck_ = 0.0; // seconds before a hedge
    double rest_ = 0.0;
    Walker parrot_;
    bool parrot_looks_left_ = false;
    std::vector<Cell> fruits_;
    double fruit_in_;
    double time_left_;
    int lives_;
    Winner winner_ = Winner::Nobody;
};

} // namespace ce::core::chase
