#pragma once

#include "core/minigames/circus/elephant/elephant.hpp"
#include "render/models.hpp"

#include <raylib.h>

#include <vector>

namespace ce::render::circus
{

// The look of the elephant: the felt pictures of its poses (owner, 2026-12-26, CEL-00149);
// without them the model from assets/models/, and grey blocks when `model` is nullptr too.
// `seconds` - the world clock, for what moves by itself (tears).
void draw_elephant(const core::circus::Elephant& elephant, const std::vector<Texture2D>& poses,
                   const GameModel* model, double seconds);

// Where the elephant's feet touch the line along x: the model on two legs stands on its hind
// feet, behind the middle of the body - its shadow goes there (CEL-00133).
float elephant_feet_x(const core::circus::Elephant& elephant, const std::vector<Texture2D>& poses,
                      const GameModel* model);

} // namespace ce::render::circus
