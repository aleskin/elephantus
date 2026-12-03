#pragma once

#include "core/minigames/circus/elephant/elephant.hpp"
#include "render/models.hpp"

namespace ce::render::circus
{

// The look of the elephant: assets/models/elephant.glb when there is one (CEL-00067-02),
// otherwise grey blocks. `model` may be nullptr.
// `seconds` - the world clock, for what moves by itself (tears).
void draw_elephant(const core::circus::Elephant& elephant, const GameModel* model, double seconds);

} // namespace ce::render::circus
