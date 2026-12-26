#include "render/minigames/snake/snake_play.hpp"

#include "core/minigames/snake/level/level.hpp"
#include "core/minigames/snake/snake.hpp"
#include "render/minigames/common/level_play.hpp"
#include "render/minigames/snake/hud.hpp"
#include "render/minigames/snake/scene.hpp"

#include <string_view>
#include <vector>

namespace ce::render::snake
{

namespace
{

// Owner (2026-12-26, CEL-00154): the parrot cries when it flies up, the snake hisses when it
// presses itself down; up, down does both.
std::vector<sound::Cue> move_cues(core::snake::Pose pose)
{
    switch (pose)
    {
    case core::snake::Pose::FlyTogether:
        return {sound::Cue::Jump, sound::Cue::ParrotCry};
    case core::snake::Pose::ParrotUp:
        return {sound::Cue::ParrotCry, sound::Cue::SnakeHiss};
    case core::snake::Pose::Ducked:
        return {sound::Cue::SnakeHiss};
    case core::snake::Pose::Normal:
    case core::snake::Pose::WingsOpen:
    case core::snake::Pose::Pressed:
        return {};
    }
    return {};
}

// Owner (2026-12-19, CEL-00128): the ringmaster calls the trick and says "bravo" on the podium.
std::vector<sound::Cue> cues_for(const core::snake::Event& event)
{
    switch (event.kind)
    {
    case core::snake::EventKind::TrickCall:
        return {sound::Cue::AlleOp};
    case core::snake::EventKind::MoveStarted:
        return move_cues(event.pose);
    case core::snake::EventKind::Landed:
        return {sound::Cue::Land};
    case core::snake::EventKind::ObstaclePassed:
        return {sound::Cue::HoopPassed};
    case core::snake::EventKind::Hit:
        return {sound::Cue::Sad, sound::Cue::Sigh};
    case core::snake::EventKind::LevelFinished:
        return {sound::Cue::Applause, sound::Cue::Bravo};
    case core::snake::EventKind::FreeTrick:
        return {sound::Cue::Praise};
    case core::snake::EventKind::Joined:
    case core::snake::EventKind::MoveDone:
        return {};
    }
    return {};
}

class SnakePlay : public LevelPlay<core::snake::SnakeMinigame>
{
public:
    SnakePlay(const std::filesystem::path& assets, const core::KvDocument& config,
              const core::MinigameSetup& setup)
        : LevelPlay(assets, core::snake::load_campaign(core::snake::campaign_path(assets)),
                    core::snake::load_level, config, setup)
    {
    }

    sound::Tune tune() const override
    {
        return sound::Tune::Snake;
    }

protected:
    Vector2 draw_world(double alpha) const override
    {
        return draw_scene(game_.game().world(), props_, alpha);
    }

    void draw_run_hud(const core::ButtonLabels& labels, std::string_view holder) const override
    {
        draw_hud(game_.game(), labels, holder);
    }

    std::vector<sound::Cue> cues_of(const core::snake::Event& event) const override
    {
        return cues_for(event);
    }
};

} // namespace

std::unique_ptr<MinigamePlay> start(const std::filesystem::path& assets,
                                    const core::KvDocument& config, core::MinigameSetup setup)
{
    return std::make_unique<SnakePlay>(assets, config, setup);
}

} // namespace ce::render::snake
