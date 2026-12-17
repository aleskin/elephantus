#include "render/minigames/circus/obstacles/obstacle.hpp"
#include "render/minigames/common/feather.hpp"

namespace ce::render::circus
{

namespace
{

constexpr float float_above_floor = 0.05f;
constexpr float on_the_path = 0.25f;
// The soft hat tip may stick out above what the elephant really touches: kinder than the
// other way round.
constexpr float hat_above_bottom = 0.1f;

} // namespace

// look = feather: the magic feather floating on the path (CEL-00110), no ring (owner
// 2026-12-16). It is about as tall as what the elephant jumps over and stands on the
// elephant's line (draw_magic_feather moves the picture back by as much as on_the_path).
void draw_hoop_with_feather(const core::circus::Hoop& hoop, Props& props)
{
    const float height =
        static_cast<float>(hoop.bottom()) - float_above_floor + hat_above_bottom;
    if (height <= 0.1f)
    {
        return;
    }
    const Vector3 bottom{static_cast<float>(hoop.x), float_above_floor, on_the_path};
    draw_magic_feather(props.feather, bottom, height);
}

} // namespace ce::render::circus
