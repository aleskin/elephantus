#pragma once

#include "core/minigames/snake/world/world.hpp"
#include "render/sprites.hpp"

namespace ce::render::snake
{

// The whole frame for a world: camera, circus hall with `audience`, obstacles, pedestal, the pair.
void draw_scene(const core::snake::World& world, SpriteSet& audience, double alpha);

} // namespace ce::render::snake
