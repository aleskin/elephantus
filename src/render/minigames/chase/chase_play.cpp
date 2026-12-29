#include "render/minigames/chase/chase_play.hpp"

#include "core/minigames/chase/chase.hpp"
#include "render/minigames/chase/hud.hpp"
#include "render/minigames/chase/scene.hpp"

#include <string>
#include <vector>

namespace ce::render::chase
{

namespace
{

std::vector<sound::Cue> cues_for(core::chase::Event event)
{
    switch (event)
    {
    case core::chase::Event::FruitDropped:
        return {sound::Cue::Land};
    case core::chase::Event::FruitEaten:
        return {sound::Cue::HoopPassed};
    case core::chase::Event::Bumped:
        return {sound::Cue::Sigh};
    case core::chase::Event::Hugged:
        return {sound::Cue::Applause, sound::Cue::Bravo};
    case core::chase::Event::TimeUp:
    case core::chase::Event::NoLives:
        return {sound::Cue::Applause, sound::Cue::ParrotCry};
    }
    return {};
}

class ChasePlay : public MinigamePlay
{
public:
    ChasePlay(const std::filesystem::path& assets, const core::KvDocument& config,
              const core::MinigameSetup& setup)
        : game_(config, setup)
        , pictures_(assets)
    {
    }

    core::Minigame& game() override
    {
        return game_;
    }

    void draw(const core::ButtonLabels& /*labels*/, double alpha) const override
    {
        draw_scene(game_, pictures_, alpha);
        draw_hud(game_);
    }

    std::vector<sound::Cue> take_cues() override
    {
        std::vector<sound::Cue> cues;
        for (const core::chase::Event event : game_.take_events())
        {
            const std::vector<sound::Cue> now = cues_for(event);
            cues.insert(cues.end(), now.begin(), now.end());
        }
        return cues;
    }

    std::string music() const override
    {
        return "cannibal_dance";
    }

private:
    core::chase::ChaseMinigame game_;
    // Loaded on the first frame: a script starts the game before the window opens.
    mutable Pictures pictures_;
};

} // namespace

std::unique_ptr<MinigamePlay> start(const std::filesystem::path& assets,
                                    const core::KvDocument& config, core::MinigameSetup setup)
{
    return std::make_unique<ChasePlay>(assets, config, setup);
}

} // namespace ce::render::chase
