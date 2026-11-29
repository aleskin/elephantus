#pragma once

#include "core/minigames/circus/world/world.hpp"
#include "render/models.hpp"

namespace ce::render::circus
{

// The whole frame for a world: camera, place, objects, elephant.
// The place must have a view (check with find_location() when the level is loaded).
// `elephant` is the model from assets/models/, nullptr for the grey blocks.
void draw_scene(const core::circus::World& world, const GameModel* elephant, double alpha);

} // namespace ce::render::circus
