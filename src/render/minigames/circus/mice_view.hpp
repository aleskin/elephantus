#pragma once

#include "core/minigames/circus/objects/mice.hpp"
#include "render/sprites.hpp"

#include <vector>

namespace ce::render::circus
{

// The packs of mice on the run (CEL-00057), drawn inside the stage line after the elephant: a
// few felt mice of assets/sprites/mouse_poses (the steps of the run in order) one after another
// along the pack, a little in front of the line, so they are seen running under the salto.
// Without pictures - grey balls. No mouse is drawn at or past `end_x`.
void draw_mice(const std::vector<core::circus::MicePack>& packs, SpriteSet& pictures,
               double focus_x, double end_x, double time);
// The packs that run along this lane of the street, on its line (CEL-00170).
void draw_mice_of_lane(const std::vector<core::circus::MicePack>& packs, int lane,
                       SpriteSet& pictures, double focus_x, double time);

} // namespace ce::render::circus
