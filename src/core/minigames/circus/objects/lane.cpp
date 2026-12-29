#include "core/minigames/circus/objects/lane.hpp"

#include <cmath>

namespace ce::core::circus
{

bool on_lane(double across, int lane)
{
    return std::abs(across - lane) <= 0.5;
}

int parse_lane(const KvEntry& entry)
{
    if (entry.value == "near")
    {
        return near_lane;
    }
    if (entry.value == "middle")
    {
        return middle_lane;
    }
    if (entry.value == "far")
    {
        return far_lane;
    }
    throw KvError(entry.line,
                  "unknown lane '" + entry.value + "': near, middle or far; for mice also all");
}

} // namespace ce::core::circus
