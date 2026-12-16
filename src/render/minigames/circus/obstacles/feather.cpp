#include "render/minigames/circus/obstacles/obstacle.hpp"
#include "render/minigames/common/feather.hpp"

#include <algorithm>

namespace ce::render::circus
{

namespace
{

constexpr float feather_height = 0.55f;
constexpr float float_above_floor = 0.05f;
constexpr float gap_under_ring = 0.08f;
// Without the ring the feather stands on the path, not behind it: closer and bigger.
constexpr float on_the_path = 0.25f;
// The soft hat tip may stick out above what the elephant really touches: kinder than the
// other way round.
constexpr float hat_above_bottom = 0.1f;

} // namespace

// look = feather: the ring on its pole and the magic feather floating under it (CEL-00110).
// Only the picture: the elephant jumps through the ring as over every other hoop. Without the
// ring (level 1, owner 2026-12-15) the feather is about as tall as what the elephant jumps.
void draw_hoop_with_feather(const core::circus::Hoop& hoop, Props& props)
{
    float height = static_cast<float>(hoop.bottom()) - float_above_floor + hat_above_bottom;
    float z = on_the_path;
    if (hoop.ring)
    {
        draw_ring(hoop);
        draw_pole(hoop);
        height = std::min(feather_height, height - hat_above_bottom - gap_under_ring);
        z = 0.0f;
    }
    if (height <= 0.1f)
    {
        return;
    }
    const Vector3 bottom{static_cast<float>(hoop.x), float_above_floor, z};
    draw_magic_feather(props.feather, bottom, height);
}

} // namespace ce::render::circus
