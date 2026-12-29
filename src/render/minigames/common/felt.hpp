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
// That drum on the stage line at `x`, its middle on the line like the ring's (CEL-00133), with
// its shadow, without depth: the hero drawn after it is always in front.
void draw_drum_on_path(Props& props, float x, float radius, float height);
// The circus barrier (owner, 2026-12-21, CEL-00135): red and white like the tent, gold trim.
// A post from `foot` up, banded red and white, a gold ball on top.
void draw_striped_post(Vector3 foot, float height, float radius);
// A bar across the path (along z) around `centre`, banded red and white, gold caps at the ends.
void draw_striped_bar(Vector3 centre, float length, float radius);
// A curtain across the path at `x` from `bottom` to `top`: red and white stripes up
// and down, a gold hem with pompons at the bottom; `width` along x, `depth` along z.
void draw_striped_curtain(float x, float bottom, float top, float width, float depth);
// A box with horizontal bands from the floor up, two colours one after another.
void draw_banded_box(Vector3 bottom, Vector3 size, int bands, Color first, Color second);
// A flat five-pointed star facing the camera (+z).
void draw_star(Vector3 centre, float radius, Color colour);
// The finish podium on the stage line (CEL-00115): a box in red and white felt bands, a gold top,
// a yellow star in front and the cup with the red bow just behind the hero. Its front is at
// path_front (stage.hpp); `size` - width, height, depth. Without `with_cup` the cup is gone: the
// hero has it.
void draw_circus_podium(Props& props, float x, Vector3 size, int bands, bool with_cup = true);
// The golden cup of a beaten record in the hands of the hero standing at `feet` (owner,
// 2026-12-29, CEL-00169). `taken` - from 0, the cup still where it stood on the podium at
// `podium_x`, to 1, the cup in the hands.
void draw_record_cup(Props& props, float podium_x, Vector3 feet, float taken);
// The first half of the flight: the cup is still behind the hero.
bool record_cup_behind(float taken);

} // namespace ce::render
