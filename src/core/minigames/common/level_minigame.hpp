#pragma once

#include "core/minigames/common/level_game.hpp"
#include "core/party/minigame.hpp"

#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ce::core
{

// A mini-game with levels for one player at a time, as the party sees it: LevelGame<Rules>
// behind the Minigame interface. On top of what LevelGame needs, Rules gives:
//   static const MinigameInfo& info();
//   static Tunables read_tunables(const KvDocument& config);
template <typename Rules> class LevelMinigame : public Minigame
{
public:
    using Game = LevelGame<Rules>;
    using Event = typename Rules::Event;

    // Throws std::invalid_argument when the setup is not for one player.
    LevelMinigame(Campaign campaign, typename Game::LevelLoader loader, const KvDocument& config,
                  MinigameSetup setup = {})
        : game_((check(setup), std::move(campaign)), std::move(loader),
                Rules::read_tunables(config), setup.record)
    {
        if (setup.start_level != 0)
        {
            go_to_level(setup.start_level);
        }
    }

    const Game& game() const
    {
        return game_;
    }
    // What happened since the last call (for sounds); the list is emptied.
    std::vector<Event> take_events()
    {
        return std::exchange(events_, {});
    }

    const MinigameInfo& info() const override
    {
        return Rules::info();
    }
    void step(std::span<const InputFrame> players, double dt) override
    {
        const std::vector<Event> events =
            game_.step(players.empty() ? InputFrame{} : players.front(), dt);
        events_.insert(events_.end(), events.begin(), events.end());
    }
    // Never lost: when the game is over its points count.
    MinigameOutcome outcome() const override
    {
        return game_.phase() == RunPhase::Done ? MinigameOutcome::Won : MinigameOutcome::Playing;
    }
    int points(int /*player*/) const override
    {
        return game_.best();
    }
    void apply_config(const KvDocument& config) override
    {
        game_.set_tunables(Rules::read_tunables(config));
    }
    int level_count() const override
    {
        return static_cast<int>(game_.level_count());
    }
    int level() const override
    {
        return static_cast<int>(game_.level_index());
    }
    void go_to_level(int index) override
    {
        if (index < 0)
        {
            throw std::out_of_range("no level " + std::to_string(index + 1));
        }
        game_.go_to_level(static_cast<std::size_t>(index));
    }

private:
    static void check(const MinigameSetup& setup)
    {
        if (!fits(Rules::info().style, setup))
        {
            throw std::invalid_argument(std::string{Rules::info().id} +
                                        " is played by one player at a time");
        }
    }

    Game game_;
    std::vector<Event> events_;
};

} // namespace ce::core
