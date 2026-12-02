#pragma once

#include "core/minigames/snake/game/game.hpp"
#include "core/party/minigame.hpp"

#include <filesystem>
#include <vector>

namespace ce::core::snake
{

// The snake and the parrot crawling on together. One player per run.
extern const MinigameInfo info;

// assets/minigames/snake/levels/campaign.txt
std::filesystem::path campaign_path(const std::filesystem::path& assets);

class SnakeMinigame : public Minigame
{
public:
    // Throws std::invalid_argument when the setup does not fit the snake and the parrot (one
    // player).
    SnakeMinigame(Campaign campaign, Game::LevelLoader loader, const KvDocument& config,
                  MinigameSetup setup = {});

    const Game& game() const;
    // What happened since the last call (for sounds); the list is emptied.
    std::vector<Event> take_events();

    const MinigameInfo& info() const override;
    void step(std::span<const InputFrame> players, double dt) override;
    MinigameOutcome outcome() const override;
    int points(int player) const override;
    void apply_config(const KvDocument& config) override;
    int level_count() const override;
    int level() const override;
    void go_to_level(int index) override;

private:
    Game game_;
    std::vector<Event> events_;
};

} // namespace ce::core::snake
