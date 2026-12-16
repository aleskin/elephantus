#include "render/minigames/circus/obstacles/obstacle.hpp"

#include "render/minigames/common/felt.hpp"
#include "render/soft_shapes.hpp"

#include <raylib.h>

namespace ce::render::circus
{

namespace
{

// A circus drum on the floor, no ring (owner 2026-12-16): the elephant saltos over it.
constexpr float drum_radius = 0.4f;
constexpr float drum_rim = 0.06f;
constexpr int drum_slices = 16;
constexpr int drum_stripes = 8;
// Red and white felt stripes, gold rims and a blue star: the picture Polina chose (CEL-00115).
constexpr Color drum_red{226, 50, 43, 255};
constexpr Color drum_white{251, 248, 240, 255};
constexpr Color drum_rim_color{244, 210, 60, 255};
constexpr Color star_color{63, 167, 214, 255};

} // namespace

// look = drum: the drum is as tall as what the elephant jumps over.
void draw_hoop_on_drum(const core::circus::Hoop& hoop, Props& /*props*/)
{
    const float height = static_cast<float>(hoop.bottom());
    const float z = behind_the_elephant - drum_radius;
    const float x = static_cast<float>(hoop.x);
    if (height <= 2.0f * drum_rim)
    {
        return;
    }
    draw_striped_drum(Vector3{x, 0.0f, z}, drum_radius, height, drum_stripes, drum_red,
                      drum_white);
    const float rim = drum_radius + 0.02f;
    soft_cylinder(Vector3{x, 0.0f, z}, Vector3{x, drum_rim, z}, rim, rim, drum_rim_color,
                  drum_slices);
    soft_cylinder(Vector3{x, height - drum_rim, z}, Vector3{x, height, z}, rim, rim,
                  drum_rim_color, drum_slices);
    draw_star(Vector3{x, height / 2.0f, z + drum_radius + 0.01f}, height * 0.25f, star_color);
}

} // namespace ce::render::circus
