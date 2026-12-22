#pragma once

#include "render/sprites.hpp"

#include <raylib.h>

namespace ce::render
{

// The magic witch feather (CEL-00110), drawn inside BeginMode3D: the felt feather in a purple
// witch hat with a broom from the picture Polina chose (CEL-00115). The picture stands right at
// `bottom` and writes no depth: draw it before the heroes, and they pass in front of it. Without
// `pictures` - a stand-in from shapes. It fits into `height` metres above `bottom` (the middle of
// its lowest point).
void draw_magic_feather(SpriteSet& pictures, Vector3 bottom, float height);
// That feather at `x` on the stage line, `bottom` above the floor, with its shadow on the
// floor under it (CEL-00133).
void draw_feather_on_line(SpriteSet& pictures, float x, float bottom, float height);

} // namespace ce::render
