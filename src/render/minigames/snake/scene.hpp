#pragma once

#include "core/minigames/snake/world/world.hpp"

namespace ce::render::snake
{

// The whole frame for a world: camera, floor, obstacles, pedestal, the pair.
void draw_scene(const core::snake::World& world, double alpha);

} // namespace ce::render::snake
