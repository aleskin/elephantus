#include "core/minigames/circus/objects/hoop.hpp"

#include <algorithm>
#include <array>

namespace ce::core::circus
{

namespace
{

// Owner (2026-11-30): obstacles differ only in how they look; more looks come later
// (CEL-00078). A new look = a name here + a file in render/minigames/circus/obstacles/.
constexpr std::array<std::string_view, 2> hoop_looks = {"stand", "drum"};
// Looks that are never picked for "random": only where the level file asks for them.
constexpr std::array<std::string_view, 1> placed_looks = {Hoop::feather_look};

// SplitMix64: the same numbers on every machine, so the game and the shots repeat.
std::uint64_t mix(std::uint64_t value)
{
    value += 0x9E3779B97F4A7C15ull;
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
    return value ^ (value >> 31);
}

} // namespace

bool is_known_hoop_look(std::string_view name)
{
    return std::find(hoop_looks.begin(), hoop_looks.end(), name) != hoop_looks.end() ||
           std::find(placed_looks.begin(), placed_looks.end(), name) != placed_looks.end();
}

std::string_view pick_hoop_look(std::uint64_t seed, std::size_t index)
{
    return hoop_looks[mix(mix(seed) + index) % hoop_looks.size()];
}

double Hoop::bottom() const
{
    return height - radius;
}

double Hoop::top() const
{
    return height + radius;
}

Hoop parse_hoop(const KvSection& section)
{
    Hoop hoop;
    hoop.x = section.require_number("x");
    hoop.height = section.number("height", Hoop::default_height);
    hoop.radius = section.number("radius", Hoop::default_radius);
    hoop.look = section.text("look", Hoop::random_look);
    if (hoop.look != Hoop::random_look && !is_known_hoop_look(hoop.look))
    {
        throw KvError(section.find("look")->line, "unknown hoop look '" + hoop.look + "'");
    }
    hoop.ring = section.flag("ring", true);
    if (!hoop.ring && hoop.look != "drum" && hoop.look != Hoop::feather_look)
    {
        throw KvError(section.find("ring")->line, "a hoop without a ring needs look = drum or "
                                                  "look = feather: there is nothing to jump over");
    }
    if (hoop.radius <= 0.0)
    {
        throw KvError(section.find("radius")->line, "hoop radius must be above zero");
    }
    if (hoop.bottom() < 0.0)
    {
        throw KvError(section.line(), "hoop goes below the floor: height must be at least radius");
    }
    return hoop;
}

} // namespace ce::core::circus
