#include "render/minigames/circus/obstacles/obstacle.hpp"

#include "render/minigames/common/felt.hpp"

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

// look = drum: the ring on its pole and a drum under it.
void draw_hoop_on_drum(const core::circus::Hoop& hoop, Props& /*props*/)
{
    draw_ring(hoop);
    draw_pole(hoop);

    const float x = static_cast<float>(hoop.x);
    const float height = std::min(drum_height, static_cast<float>(hoop.bottom()) - 0.05f);
    if (height <= 2.0f * drum_rim)
    {
        return;
    }
    draw_striped_drum(Vector3{x, 0.0f, 0.0f}, drum_radius, height, drum_stripes, drum_red,
                      drum_white);
    DrawCylinder(Vector3{x, 0.0f, 0.0f}, drum_radius + 0.02f, drum_radius + 0.02f, drum_rim,
                 drum_slices, drum_rim_color);
    DrawCylinder(Vector3{x, height - drum_rim, 0.0f}, drum_radius + 0.02f, drum_radius + 0.02f,
                 drum_rim, drum_slices, drum_rim_color);
    draw_star(Vector3{x, height / 2.0f, drum_radius + 0.01f}, height * 0.25f, star_color);
}

} // namespace ce::render::circus
