#pragma once

#include "core/minigames/circus/objects/clown.hpp"
#include "core/minigames/circus/objects/level_object.hpp"
#include "core/minigames/common/campaign.hpp"
#include "core/text/kv_file.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ce::core::circus
{

// Places a level can happen in. The look of each one lives in render/minigames/circus/locations/.
bool is_known_location(std::string_view name);
// Owner (2026-12-29, CEL-00027): three lanes to step between, points for food, nothing to lose.
inline constexpr std::string_view street_location = "street";

// One level: where it happens and what stands on the path. The path runs from x = 0
// to x = length; the level is finished by landing on its podium, or at x = length if it
// has none.
struct LevelData
{
    std::string title;
    std::string music; // assets/sounds/music/<music>.ogg, empty - silence
    std::string location;
    double length = 0.0;
    double start_x = 0.0;
    // How much faster the elephant walks after every hoop passed, metres per second.
    double speed_up = 0.0;
    // Hoops with look = random get their look from this number: change it to reshuffle.
    std::uint64_t seed = 0;
    std::vector<LevelObject> objects; // sorted by x
    // The fight with the clown (CEL-00138): no objects then, the stages bring them, and the
    // path has no end - the elephant finishes on the fallen clown.
    std::optional<Clown> clown;

    bool street() const;
};

// Level file: one [level] section (title, music, location, length, start, speed_up, seed) and one
// section per object ([hoop], [podium], ...); at most one [podium]. Or, for the fight: one [clown]
// and its [stage] sections in order, without objects.
LevelData parse_level(const KvDocument& document);
LevelData load_level(const std::filesystem::path& path);

using ce::core::Campaign;
using ce::core::load_campaign;
using ce::core::parse_campaign;

} // namespace ce::core::circus
