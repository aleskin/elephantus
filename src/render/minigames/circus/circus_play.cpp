#include "render/minigames/circus/circus_play.hpp"

#include "core/minigames/circus/circus.hpp"
#include "render/minigames/circus/elephant_play.hpp"
#include "render/minigames/circus/locations/location.hpp"
#include "render/minigames/circus/obstacles/obstacle.hpp"

#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace ce::render::circus
{

namespace
{

class CircusPlay : public ElephantPlay<core::circus::CircusMinigame>
{
public:
    using ElephantPlay::ElephantPlay;

    sound::Tune tune() const override
    {
        return fight() ? sound::Tune::Clown : sound::Tune::March;
    }
};

} // namespace

void check_drawable(const core::circus::LevelData& level, const std::filesystem::path& path)
{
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
    case core::circus::EventKind::FoodEaten:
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

std::unique_ptr<MinigamePlay> start(const std::filesystem::path& assets,
                                    const core::KvDocument& config, core::MinigameSetup setup)
{
    return std::make_unique<CircusPlay>(
        assets, core::circus::load_campaign(core::circus::campaign_path(assets)),
        core::circus::load_level, config, setup);
}

} // namespace ce::render::circus
