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

} // namespace

// look = feather: the ring on its pole and the magic feather floating under it (CEL-00110).
// Only the picture: the elephant jumps through the ring as over every other hoop.
void draw_hoop_with_feather(const core::circus::Hoop& hoop, Props& props)
{
    draw_ring(hoop);
    draw_pole(hoop);

    const float room = static_cast<float>(hoop.bottom()) - gap_under_ring - float_above_floor;
    const float height = std::min(feather_height, room);
    if (height <= 0.1f)
    {
        return;
    }
    const Vector3 bottom{static_cast<float>(hoop.x), float_above_floor, 0.0f};
    draw_magic_feather(props.feather, bottom, height);
}

} // namespace ce::render::circus
