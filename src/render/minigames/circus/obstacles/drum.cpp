#include "render/minigames/circus/obstacles/obstacle.hpp"

#include "render/minigames/common/felt.hpp"

namespace ce::render::circus
{

namespace
{

// A circus drum on the floor, no ring (owner 2026-12-16): the elephant saltos over it.
constexpr float drum_radius = 0.4f;

} // namespace

// look = drum: the drum is as tall as what the elephant jumps over. It stands on the stage
// line; the elephant is drawn after it and always in front.
void draw_hoop_on_drum(const core::circus::Hoop& hoop, Props& props)
{
    draw_drum_on_path(props, static_cast<float>(hoop.x), drum_radius,
                      static_cast<float>(hoop.bottom()));
}

} // namespace ce::render::circus
