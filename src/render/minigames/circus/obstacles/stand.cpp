#include "render/minigames/circus/obstacles/obstacle.hpp"

#include "render/minigames/common/hoop_parts.hpp"

namespace ce::render::circus
{

// look = stand: the ring on its pole, nothing under it.
void draw_hoop_on_stand(const core::circus::Hoop& hoop, Props& /*props*/)
{
    const float x = static_cast<float>(hoop.x);
    const float cy = static_cast<float>(hoop.height);
    const float r = static_cast<float>(hoop.radius);
    draw_circus_ring(x, cy, r);
    draw_ring_pole(x, cy, r);
}

} // namespace ce::render::circus
