#pragma once

#include "core/minigames/circus/level/level.hpp"
#include "core/minigames/circus/world/world.hpp"
#include "render/minigames/circus/hud.hpp"
#include "render/minigames/circus/scene.hpp"
#include "render/minigames/common/level_play.hpp"

#include <filesystem>
#include <string_view>
#include <utility>
#include <vector>

namespace ce::render::circus
{

// Makes sure the game knows how to draw the level's place and its hoops.
void check_drawable(const core::circus::LevelData& level, const std::filesystem::path& path);
// What the events of the elephant's levels sound like; `fight` - with the clown.
std::vector<sound::Cue> cues_for(core::circus::EventKind kind, bool fight);

// How a mini-game about the elephant is drawn and heard: the circus and the street. Game is its
// core::LevelMinigame.
template <typename Game> class ElephantPlay : public LevelPlay<Game>
{
public:
    ElephantPlay(const std::filesystem::path& assets, core::Campaign campaign,
                 typename Game::Game::LevelLoader load, const core::KvDocument& config,
                 const core::MinigameSetup& setup)
        : LevelPlay<Game>(
              assets, std::move(campaign),
              [load = std::move(load)](const std::filesystem::path& path)
              {
                  core::circus::LevelData level = load(path);
                  check_drawable(level, path);
                  return level;
              },
              config, setup)
        , models_(assets / "models")
    {
    }

protected:
    Vector2 draw_world(double alpha) const override
    {
        return draw_scene(world(), models_.find("elephant"), this->props_, alpha,
                          this->game_.game().record_beaten());
    }

    void draw_run_hud(const core::ButtonLabels& labels, std::string_view holder) const override
    {
        draw_hud(world(), hud::run_view(this->game_.game()), labels, holder);
    }

    std::vector<sound::Cue> cues_of(const core::circus::Event& event) const override
    {
        return cues_for(event.kind, fight());
    }

    bool fight() const
    {
        return world().level().clown.has_value();
    }

private:
    const core::circus::World& world() const
    {
        return this->game_.game().world();
    }

    // Loaded on the first frame, like the props.
    mutable Models models_;
};

} // namespace ce::render::circus
