#pragma once

#include "core/minigames/circus/elephant/elephant.hpp"
#include "render/models.hpp"

namespace ce::render::circus
{

// The look of the elephant: assets/models/elephant.glb when there is one (CEL-00067-02),
// otherwise grey blocks. `model` may be nullptr.
// `seconds` - the world clock, for what moves by itself (tears).
void draw_elephant(const core::circus::Elephant& elephant, const GameModel* model, double seconds);

// Where the elephant's feet touch the line along x: on two legs it stands on its hind feet,
// behind the middle of the body - its shadow goes there (CEL-00133).
float elephant_feet_x(const core::circus::Elephant& elephant, bool with_model);

} // namespace ce::render::circus
