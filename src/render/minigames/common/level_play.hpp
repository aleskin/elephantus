#pragma once

#include "core/minigames/common/level_header.hpp"
#include "render/minigame_play.hpp"
#include "render/minigames/common/hud_parts.hpp"
#include "render/minigames/common/props.hpp"

#include <raylib.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ce::render
{

// How a mini-game with levels is drawn and heard; Game is its core::LevelMinigame. The
// mini-game itself only says how its world and its HUD look and what its events sound like.
template <typename Game> class LevelPlay : public MinigamePlay
{
public:
    core::Minigame& game() override
    {
        return game_;
    }

    void draw(const core::ButtonLabels& labels, double alpha) const override
    {
        const Vector2 over_hero = draw_world(alpha);
        draw_run_hud(labels, game_.game().record_beaten() ? std::string_view{} : record_holder_);
        hud::draw_gains(game_.game().gains(), over_hero);
    }

    std::vector<sound::Cue> take_cues() override
    {
        std::vector<sound::Cue> cues;
        for (const typename Game::Event& event : game_.take_events())
        {
            const std::vector<sound::Cue> now = cues_of(event);
            cues.insert(cues.end(), now.begin(), now.end());
        }
        return cues;
    }

    std::string music() const override
    {
        return core::tune_of(game_.game().world().level().music, seed_);
    }

protected:
    LevelPlay(const std::filesystem::path& assets, core::Campaign campaign,
              typename Game::Game::LevelLoader loader, const core::KvDocument& config,
              const core::MinigameSetup& setup)
        : game_(std::move(campaign), std::move(loader), config, setup)
        , props_(assets, setup.guests)
        , record_holder_(setup.record_holder)
        , seed_(setup.seed)
    {
    }

    // The point on the screen over the hero, where the points just won fly up from.
    virtual Vector2 draw_world(double alpha) const = 0;
    // `holder` - whose the record is, empty while this run holds it.
    virtual void draw_run_hud(const core::ButtonLabels& labels, std::string_view holder) const = 0;
    virtual std::vector<sound::Cue> cues_of(const typename Game::Event& event) const = 0;

    Game game_;
    // Loaded on the first frame: a script starts the game before the window opens.
    mutable Props props_;

private:
    std::string record_holder_;
    std::uint64_t seed_; // chooses among the tunes of a level
};

} // namespace ce::render
