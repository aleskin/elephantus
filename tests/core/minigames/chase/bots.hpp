#pragma once

#include "core/minigames/chase/world/world.hpp"

#include <array>
#include <cstdint>
#include <deque>
#include <optional>
#include <vector>

namespace ce::core::chase::bots
{

// How good a player is.
struct Skill
{
    double reaction = 0.0; // seconds he sees the other one late
    double slip = 0.0;     // the share of the turns he does not think about
};

inline constexpr Skill beginner{0.35, 0.18};
inline constexpr Skill average{0.25, 0.08};
inline constexpr Skill expert{0.15, 0.02};

// The perfect chase in this maze when both go a cell at a time and the snake has no body.
class PerfectChase
{
public:
    static constexpr int never = 99;

    explicit PerfectChase(const Maze& maze);
    // Moves until the hug; the snake at `head` came there going `heading` and is to move.
    int moves(Cell head, Direction heading, Cell parrot) const;

private:
    static constexpr int longest = 40;

    std::size_t state(std::size_t head, std::size_t heading, std::size_t parrot) const;
    bool caught_whatever_he_does(const std::vector<unsigned char>& known, std::size_t head,
                                 std::size_t heading, std::size_t parrot) const;

    const Maze& maze_;
    std::size_t cells_;
    std::vector<std::array<int, 4>> neighbours_; // -1 - a hedge
    std::vector<unsigned char> moves_;
};

// Shows how something was `delay` seconds ago.
template <typename Seen> class LateEye
{
public:
    explicit LateEye(double delay)
        : delay_(delay)
    {
    }

    const Seen& look(const Seen& now, double dt)
    {
        seen_.push_back(now);
        while (static_cast<double>(seen_.size()) * dt > delay_ + dt)
        {
            seen_.pop_front();
        }
        return seen_.front();
    }

private:
    double delay_;
    std::deque<Seen> seen_;
};

class SnakeBot
{
public:
    SnakeBot(const PerfectChase& chase, Skill skill, std::uint64_t seed);
    std::optional<Direction> think(const World& world, double dt);

private:
    std::optional<Direction> best_turn(const World& world, Cell parrot);

    const PerfectChase& chase_;
    Skill skill_;
    Dice dice_;
    LateEye<Cell> eye_;
    std::optional<Direction> held_;
    std::optional<Direction> next_;
    double press_in_ = 0.0;
    double stood_for_ = 0.0; // seconds without crawling
    std::optional<Cell> thought_at_;
};

class ParrotBot
{
public:
    ParrotBot(const PerfectChase& chase, Skill skill, std::uint64_t seed);
    std::optional<Direction> think(const World& world, double dt);

private:
    struct Snake
    {
        Cell head;
        Direction heading = Direction::Right;
        std::vector<bool> body; // the cells she lies in
    };

    std::optional<Direction> best_way(const World& world, const Snake& snake);

    const PerfectChase& chase_;
    Skill skill_;
    Dice dice_;
    LateEye<Snake> eye_;
    std::optional<Direction> held_;
    double think_in_ = 0.0;
    std::optional<Cell> thought_at_;
};

struct Tally
{
    int rounds = 0;
    int snake_wins = 0;
    double seconds = 0.0; // of all rounds

    double snake_share() const;
    double mean_seconds() const;
};

// Plays `rounds` rounds, each in its own maze.
Tally play(const Tunables& tunables, Skill snake, Skill parrot, int rounds);

} // namespace ce::core::chase::bots
