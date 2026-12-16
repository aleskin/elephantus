#pragma once

#include "core/text/kv_file.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace ce::core::circus
{

// A circus hoop standing across the path. The ring is perpendicular to the path:
// the elephant goes through it along x.
struct Hoop
{
    // TODO(CEL-00012): hoop size and height are placeholders until Polina decides.
    static constexpr double default_height = 1.6;
    static constexpr double default_radius = 1.0;

    double x = 0.0;
    double height = default_height;
    double radius = default_radius;
    // How it looks; the rule is the same for every look (CEL-00076). "random" until the
    // level picks one from its seed.
    std::string look{random_look};
    // Owner (2026-12-15): the feather and the drum of level 1 stand without a ring - just jump
    // over them. Then only the bottom counts: the thing on the floor is bottom() tall.
    bool ring = true;

    static constexpr std::string_view random_look = "random";
    // Polina (2026-12-13): the magic witch feather floats under the ring in one place of the
    // level - jump over it. Never picked by "random"; at most one per level (CEL-00110).
    static constexpr std::string_view feather_look = "feather";

    double bottom() const;
    double top() const;
};

// Looks a hoop can have. How each one looks lives in render/minigames/circus/obstacles/.
bool is_known_hoop_look(std::string_view name);
// The look for "random": the same seed and index always give the same look.
std::string_view pick_hoop_look(std::uint64_t seed, std::size_t index);

// [hoop] section: x (required), height of the ring centre, radius, look (or "random"), ring
// (yes/no; "no" needs a look with something on the floor: drum or feather).
Hoop parse_hoop(const KvSection& section);

} // namespace ce::core::circus
