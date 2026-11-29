#pragma once

#include "core/minigames/circus/elephant/elephant.hpp"
#include "render/models.hpp"

namespace ce::render::circus
{

// The look of the elephant: assets/models/elephant.glb when there is one (CEL-00067-02),
// otherwise grey blocks. `model` may be nullptr.
void draw_elephant(const core::circus::Elephant& elephant, const GameModel* model);

} // namespace ce::render::circus
