#include "render/minigames/common/hud_parts.hpp"
#include "render/minigames/snake/snake_play.hpp"

#include "core/minigames/snake/level/level.hpp"
#include "core/minigames/snake/snake.hpp"
#include "render/minigames/snake/hud.hpp"
#include "render/minigames/snake/scene.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace ce::render::snake
{

namespace
{

// Owner (2026-12-19, CEL-00128): the ringmaster calls the trick and says "bravo" on the podium.
std::vector<sound::Cue> cues_for(core::snake::EventKind kind)
{
    switch (kind)
    {
    case core::snake::EventKind::TrickCall:
        return {sound::Cue::AlleOp};
    case core::snake::EventKind::MoveStarted:
        return {sound::Cue::Jump};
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

class SnakePlay : public MinigamePlay
{
public:
    SnakePlay(const std::filesystem::path& assets, const core::KvDocument& config,
              core::MinigameSetup setup)
        : game_(core::snake::load_campaign(core::snake::campaign_path(assets)),
                core::snake::load_level, config, setup)
        , props_(assets, setup.guests)
        , record_(setup.record)
        , record_holder_(setup.record_holder)
    {
    }

    core::Minigame& game() override
    {
        return game_;
    }

    void draw(const core::ButtonLabels& labels, double alpha) const override
    {
        const Vector2 over_hero = draw_scene(game_.game().world(), props_, alpha);
        const bool beaten = game_.game().score() > record_;
        draw_hud(game_.game(), labels, beaten ? std::string_view{} : record_holder_);
        hud::draw_gains(game_.game().gains(), over_hero);
    }

    std::vector<sound::Cue> take_cues() override
    {
        std::vector<sound::Cue> cues;
        for (const core::snake::Event& event : game_.take_events())
        {
            for (const sound::Cue cue : cues_for(event.kind))
            {
                cues.push_back(cue);
            }
        }
        return cues;
    }

private:
    core::snake::SnakeMinigame game_;
    // Loaded on the first frame: a script starts the game before the window opens.
    mutable Props props_;
    int record_;
    std::string record_holder_;
};

} // namespace

std::unique_ptr<MinigamePlay> start(const std::filesystem::path& assets,
                                    const core::KvDocument& config, core::MinigameSetup setup)
{
    return std::make_unique<SnakePlay>(assets, config, setup);
}

} // namespace ce::render::snake
