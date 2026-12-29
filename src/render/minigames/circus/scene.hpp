#pragma once

#include "core/minigames/circus/world/world.hpp"
#include "render/models.hpp"
#include "render/minigames/common/props.hpp"

#include <raylib.h>

namespace ce::render::circus
{

// The whole frame for a world: camera, place, objects, elephant.
// The place must have a view (check with find_location() when the level is loaded).
// `elephant` is the model from assets/models/, nullptr for the grey blocks; `props` - the
// spectators' and other pictures. Returns the point on the screen over the elephant's head,
// where the points just won fly up from. `record_beaten` - on the podium the elephant takes the
// golden cup.
Vector2 draw_scene(const core::circus::World& world, const GameModel* elephant, Props& props,
                   double alpha, bool record_beaten);

} // namespace ce::render::circus
