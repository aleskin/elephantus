#pragma once

#include "core/minigames/chase/world/world.hpp"
#include "core/party/minigame.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace ce::core::chase
{

// "The snake and the parrot: the chase" (CEL-00059), for two at the same time.
extern const MinigameInfo info;

// Player 0 is the snake, player 1 the parrot.
inline constexpr std::size_t snake_player = 0;
inline constexpr std::size_t parrot_player = 1;

// The way pressed in this step with X (left), B (right), Up or Down: a turn of the snake.
std::optional<Direction> pressed_way(const InputFrame& input);

// The way the parrot's player holds: of several - the one pressed last.
class Steering
{
public:
    std::optional<Direction> next(const InputFrame& input);

private:
    std::optional<Direction> last_;
};

// Round after round, each in a new maze, until the players leave.
// TODO(CEL-00172): no points and no records until Polina says what they are given for.
class ChaseMinigame : public Minigame
{
public:
    // Throws std::invalid_argument when the setup is not for two players.
    ChaseMinigame(const KvDocument& config, const MinigameSetup& setup);

    const World& world() const;
    // Seconds until the round starts, 0 while it goes on.
    double starts_in() const;
    // The round is over and A begins the next one.
    bool waits_for_next() const;
    int snake_wins() const;
    int parrot_wins() const;
    // What happened since the last call (for sounds); the list is emptied.
    std::vector<Event> take_events();

    const MinigameInfo& info() const override;
    void step(std::span<const InputFrame> players, double dt) override;
    MinigameOutcome outcome() const override;
    int points(int player) const override;
    // New numbers count from the next round.
    void apply_config(const KvDocument& config) override;

private:
    void start_round();
    // The parrot's way: the one pressed last; while a hedge is there he goes on as he goes, if
    // that is held too. Never back: he would shake to and fro.
    std::optional<Direction> parrot_way(const InputFrame& input);

    Tunables tunables_;
    Dice seeds_;
    World world_;
    // Pressed before the round has started: she turns as soon as it does.
    std::optional<Direction> snake_turn_;
    Steering parrot_;
    double starts_in_;
    double over_for_ = 0.0;
    int snake_wins_ = 0;
    int parrot_wins_ = 0;
    std::vector<Event> events_;
};

} // namespace ce::core::chase
