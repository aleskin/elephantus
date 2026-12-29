#include "core/minigames/street/street.hpp"

#include "core/minigames/circus/settings/config.hpp"
#include "core/minigames/common/campaign.hpp"
#include "core/minigames/common/knobs.hpp"

#include <array>

namespace ce::core::street
{

namespace
{

constexpr std::array<Knob<circus::Tunables>, 4> knobs = {{
    {"street.game", "food_points", &circus::Tunables::food_points},
    {"street.game", "lane_time", &circus::Tunables::lane_time},
    {"street.game", "cry_time", &circus::Tunables::cry_time},
    {"street.game", "clown_lane_time", &circus::Tunables::clown_lane_time},
}};

// Only the sections of the street: a mistake in [circus.*] is the circus's to tell.
void check_config(const KvDocument& config)
{
    read_knobs<circus::Tunables>(config, "street.", knobs);
}

} // namespace

const MinigameInfo info{"street", PlayStyle::Turns, &check_config};

const MinigameInfo& Rules::info()
{
    return street::info;
}

circus::Tunables Rules::read_tunables(const KvDocument& config)
{
    return read_knobs(config, "street.", knobs, circus::read_tunables(config));
}

circus::LevelData Rules::load_level(const std::filesystem::path& path)
{
    LevelData level = circus::load_level(path);
    if (!level.street())
    {
        throw KvError(1, path.filename().string() + ": not on the street");
    }
    return level;
}

std::filesystem::path campaign_path(const std::filesystem::path& assets)
{
    return core::campaign_path(assets, info.id);
}

} // namespace ce::core::street
