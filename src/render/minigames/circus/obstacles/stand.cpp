#include "render/minigames/circus/obstacles/obstacle.hpp"

namespace ce::render::circus
{

// look = stand: the ring on its pole, nothing under it.
void draw_hoop_on_stand(const core::circus::Hoop& hoop, Props& /*props*/)
{
    draw_ring(hoop);
    draw_pole(hoop);
}

} // namespace ce::render::circus
