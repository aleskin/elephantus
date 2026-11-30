#include "render/minigames/circus/obstacles/obstacle.hpp"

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
constexpr Color drum_color{70, 110, 210, 255};
constexpr Color drum_rim_color{250, 204, 80, 255};

} // namespace

// look = drum: the ring on its pole and a drum under it.
void draw_hoop_on_drum(const core::circus::Hoop& hoop)
{
    draw_ring(hoop);
    draw_pole(hoop);

    const float x = static_cast<float>(hoop.x);
    const float height = std::min(drum_height, static_cast<float>(hoop.bottom()) - 0.05f);
    if (height <= 2.0f * drum_rim)
    {
        return;
    }
    DrawCylinder(Vector3{x, 0.0f, 0.0f}, drum_radius, drum_radius, height, drum_slices, drum_color);
    DrawCylinder(Vector3{x, 0.0f, 0.0f}, drum_radius + 0.02f, drum_radius + 0.02f, drum_rim,
                 drum_slices, drum_rim_color);
    DrawCylinder(Vector3{x, height - drum_rim, 0.0f}, drum_radius + 0.02f, drum_radius + 0.02f,
                 drum_rim, drum_slices, drum_rim_color);
}

} // namespace ce::render::circus
