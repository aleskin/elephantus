#include "render/minigames/circus/obstacles/obstacle.hpp"

#include "render/minigames/common/felt.hpp"
#include "render/soft_shapes.hpp"

#include <raylib.h>

#include <algorithm>

namespace ce::render::circus
{

namespace
{

// A circus drum on the floor under the ring, a stand-in for future obstacles (clown, lion,
// CEL-00078). Only the picture: the elephant still has to jump through the ring (CEL-00077).
constexpr float drum_radius = 0.4f;
constexpr float drum_height = 0.55f;
constexpr float drum_rim = 0.06f;
constexpr int drum_slices = 16;
constexpr int drum_stripes = 8;
// Red and white felt stripes, gold rims and a blue star: the picture Polina chose (CEL-00115).
constexpr Color drum_red{226, 50, 43, 255};
constexpr Color drum_white{251, 248, 240, 255};
constexpr Color drum_rim_color{244, 210, 60, 255};
constexpr Color star_color{63, 167, 214, 255};

} // namespace

// look = drum: the ring on its pole and a drum under it; without the ring the drum is as tall
// as what the elephant jumps over (level 1, owner 2026-12-15).
void draw_hoop_on_drum(const core::circus::Hoop& hoop, Props& /*props*/)
{
    float height = static_cast<float>(hoop.bottom());
    if (hoop.ring)
    {
        draw_ring(hoop);
        draw_pole(hoop);
        height = std::min(drum_height, height - 0.05f);
    }
    const float x = static_cast<float>(hoop.x);
    if (height <= 2.0f * drum_rim)
    {
        return;
    }
    draw_striped_drum(Vector3{x, 0.0f, 0.0f}, drum_radius, height, drum_stripes, drum_red,
                      drum_white);
    const float rim = drum_radius + 0.02f;
    soft_cylinder(Vector3{x, 0.0f, 0.0f}, Vector3{x, drum_rim, 0.0f}, rim, rim, drum_rim_color,
                  drum_slices);
    soft_cylinder(Vector3{x, height - drum_rim, 0.0f}, Vector3{x, height, 0.0f}, rim, rim,
                  drum_rim_color, drum_slices);
    draw_star(Vector3{x, height / 2.0f, drum_radius + 0.01f}, height * 0.25f, star_color);
}

} // namespace ce::render::circus
