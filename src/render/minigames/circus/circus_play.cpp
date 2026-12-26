#include "render/minigames/common/hud_parts.hpp"
#include "render/minigames/circus/circus_play.hpp"

#include "core/minigames/circus/circus.hpp"
#include "core/minigames/circus/level/level.hpp"
#include "render/minigames/circus/hud.hpp"
#include "render/minigames/circus/locations/location.hpp"
#include "render/minigames/circus/obstacles/obstacle.hpp"
#include "render/minigames/circus/scene.hpp"

#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace ce::render::circus
{

namespace
{

// Loads a level and makes sure the game knows how to draw its place and its hoops.
core::circus::LevelData load_drawable_level(const std::filesystem::path& path)
{
    core::circus::LevelData level = core::circus::load_level(path);
    if (find_location(level.location) == nullptr)
    {
        throw std::runtime_error(path.filename().string() + ": no view for location '" +
                                 level.location + "'");
    }
    for (const core::circus::LevelObject& object : level.objects)
    {
        const auto* hoop = std::get_if<core::circus::Hoop>(&object);
        if (hoop != nullptr && find_hoop_look(hoop->look) == nullptr)
        {
            throw std::runtime_error(path.filename().string() + ": no view for hoop look '" +
                                     hoop->look + "'");
        }
    }
    return level;
}

// Owner (2026-12-19, CEL-00128): the ringmaster calls the trick and says "bravo" on the podium.
// Owner (2026-12-24, CEL-00138): in the fight the angry clown shouts "Alley-oop!" himself, laughs
// at every mistake and cries out when the mice hit his leg.
std::vector<sound::Cue> cues_for(core::circus::EventKind kind, bool fight)
{
    switch (kind)
    {
    case core::circus::EventKind::TrickCall:
        return {fight ? sound::Cue::ClownAlleOp : sound::Cue::AlleOp};
    case core::circus::EventKind::Jumped:
        return {sound::Cue::Jump};
    case core::circus::EventKind::Landed:
        return {sound::Cue::Land};
    case core::circus::EventKind::HoopPassed:
        return {sound::Cue::HoopPassed};
    case core::circus::EventKind::HoopTouched:
    case core::circus::EventKind::Fell:
    case core::circus::EventKind::PodiumHit:
    case core::circus::EventKind::MiceHit:
        return {sound::Cue::Sad, fight ? sound::Cue::ClownLaugh : sound::Cue::Sigh};
    case core::circus::EventKind::MiceRun:
        return {sound::Cue::Squeak};
    case core::circus::EventKind::LevelFinished:
        return {sound::Cue::Applause, sound::Cue::Bravo};
    case core::circus::EventKind::FreeTrick:
        return {sound::Cue::Praise};
    case core::circus::EventKind::ClownHit:
        return {sound::Cue::Land, sound::Cue::ClownHurt};
    case core::circus::EventKind::ClownFell:
        return {sound::Cue::Applause, sound::Cue::ClownHurt};
    case core::circus::EventKind::SaltoDone:
    case core::circus::EventKind::MicePassed:
    case core::circus::EventKind::ClownThrow:
    case core::circus::EventKind::HeartLost:
        return {};
    }
    return {};
}

class CircusPlay : public MinigamePlay
{
public:
    CircusPlay(const std::filesystem::path& assets, const core::KvDocument& config,
               core::MinigameSetup setup)
        : game_(core::circus::load_campaign(core::circus::campaign_path(assets)),
                load_drawable_level, config, setup)
        , models_(assets / "models")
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
        const Vector2 over_hero =
            draw_scene(game_.game().world(), models_.find("elephant"), props_, alpha);
        const bool beaten = game_.game().score() > record_;
        draw_hud(game_.game(), labels, beaten ? std::string_view{} : record_holder_);
        hud::draw_gains(game_.game().gains(), over_hero);
    }

    std::vector<sound::Cue> take_cues() override
    {
        std::vector<sound::Cue> cues;
        const bool fight = game_.game().world().level().clown.has_value();
        for (const core::circus::Event& event : game_.take_events())
        {
            for (const sound::Cue cue : cues_for(event.kind, fight))
            {
                cues.push_back(cue);
            }
        }
        return cues;
    }

private:
    core::circus::CircusMinigame game_;
    // Loaded on the first frame: a script starts the game before the window opens.
    mutable Models models_;
    mutable Props props_;
    int record_;
    std::string record_holder_;
};

} // namespace

std::unique_ptr<MinigamePlay> start(const std::filesystem::path& assets,
                                    const core::KvDocument& config, core::MinigameSetup setup)
{
    return std::make_unique<CircusPlay>(assets, config, setup);
}

} // namespace ce::render::circus
