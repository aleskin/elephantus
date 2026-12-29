#pragma once

#include "render/minigames/common/stage.hpp"

namespace ce::render::circus
{

// How far apart the lanes of the street are (CEL-00027), metres.
inline constexpr float lane_step = 1.7f;

// The line of a lane, or between two while the elephant steps over: a lane of the core counts from
// the player to the houses.
constexpr StageLine lane_line(StageLine middle, double across)
{
    return StageLine{middle.z - lane_step * static_cast<float>(across)};
}

} // namespace ce::render::circus
