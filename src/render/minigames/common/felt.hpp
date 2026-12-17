#pragma once

#include "render/minigames/common/props.hpp"

#include <raylib.h>

namespace ce::render
{

// Circus things sewn of felt like in the pictures Polina chose (CEL-00115). Inside
// BeginMode3D.

// A standing drum with vertical stripes, two colours one after another.
void draw_striped_drum(Vector3 bottom, float radius, float height, int stripes, Color first,
                       Color second);
// The circus drum from the picture Polina chose (CEL-00115): red and white felt stripes, gold
// rims and a blue star. The elephant saltos over it, the parrot carries the snake over it.
void draw_circus_drum(Vector3 bottom, float radius, float height);
// A box with horizontal bands from the floor up, two colours one after another.
void draw_banded_box(Vector3 bottom, Vector3 size, int bands, Color first, Color second);
// A flat five-pointed star facing the camera (+z).
void draw_star(Vector3 centre, float radius, Color colour);
// The cup with the red bow at the back of a podium `depth` deep, `top` the middle of its top.
void draw_cup(Props& props, Vector3 top, float depth);

} // namespace ce::render
