#include "render/minigames/snake/snake_play.hpp"

#include "core/minigames/snake/level/level.hpp"
#include "core/minigames/snake/snake.hpp"
#include "render/minigames/snake/hud.hpp"
#include "render/minigames/snake/scene.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ce::render::snake
{

namespace
{

std::optional<sound::Cue> cue_for(core::snake::EventKind kind)
{
    switch (kind)
    {
    case core::snake::EventKind::MoveStarted:
        return sound::Cue::Jump;
    case core::snake::EventKind::Landed:
        return sound::Cue::Land;
    case core::snake::EventKind::ObstaclePassed:
        return sound::Cue::HoopPassed;
    case core::snake::EventKind::Hit:
        return sound::Cue::Sad;
    case core::snake::EventKind::LevelFinished:
        return sound::Cue::Applause;
    case core::snake::EventKind::Joined:
    case core::snake::EventKind::MoveDone:
        return std::nullopt;
    }
    return std::nullopt;
}

class SnakePlay : public MinigamePlay
{
public:
    SnakePlay(const std::filesystem::path& assets, const core::KvDocument& config,
              core::MinigameSetup setup)
        : game_(core::snake::load_campaign(core::snake::campaign_path(assets)),
                core::snake::load_level, config, setup)
        , audience_(assets / "sprites" / "audience")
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
        draw_scene(game_.game().world(), audience_, alpha);
        const bool beaten = game_.game().score() > record_;
        draw_hud(game_.game(), labels, beaten ? std::string_view{} : record_holder_);
    }

    std::vector<sound::Cue> take_cues() override
    {
        std::vector<sound::Cue> cues;
        for (const core::snake::Event& event : game_.take_events())
        {
            if (const std::optional<sound::Cue> cue = cue_for(event.kind))
            {
                cues.push_back(*cue);
            }
        }
        return cues;
    }

private:
    core::snake::SnakeMinigame game_;
    // Loaded on the first frame: a script starts the game before the window opens.
    mutable SpriteSet audience_;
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
