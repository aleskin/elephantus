#include "render/minigames/street/street_play.hpp"

#include "core/minigames/street/street.hpp"
#include "render/minigames/circus/elephant_play.hpp"

namespace ce::render::street
{

namespace
{

class StreetPlay : public circus::ElephantPlay<core::street::StreetMinigame>
{
public:
    using ElephantPlay::ElephantPlay;

    sound::Tune tune() const override
    {
        return fight() ? sound::Tune::Clown : sound::Tune::Street;
    }
};

} // namespace

std::unique_ptr<MinigamePlay> start(const std::filesystem::path& assets,
                                    const core::KvDocument& config, core::MinigameSetup setup)
{
    return std::make_unique<StreetPlay>(assets,
                                        core::load_campaign(core::street::campaign_path(assets)),
                                        core::street::Rules::load_level, config, setup);
}

} // namespace ce::render::street
