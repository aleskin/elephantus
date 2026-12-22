#pragma once

#include "core/minigames/snake/world/world.hpp"
#include "render/minigames/common/props.hpp"

#include <raylib.h>

namespace ce::render::snake
{

// The whole frame for a world: camera, circus hall with the spectators of `props`, obstacles,
// pedestal, the pair. Returns the point on the screen over the pair, where the points just
// won fly up from.
Vector2 draw_scene(const core::snake::World& world, Props& props, double alpha);

} // namespace ce::render::snake
