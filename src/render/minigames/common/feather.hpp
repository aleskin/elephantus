#pragma once

#include <raylib.h>

namespace ce::render
{

// The magic witch feather (CEL-00110), drawn inside BeginMode3D: a yellow feather lying along
// the path, head to the left, with a gold band, a purple witch hat, a face and a broom. It fits
// into `height` metres above `bottom` (the middle of its lowest point). Placeholder in code
// until the picture by Polina's drawing is ready (CEL-00067).
void draw_magic_feather(Vector3 bottom, float height);

} // namespace ce::render
