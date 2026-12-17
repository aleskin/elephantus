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

} // namespace

// look = drum: the drum is as tall as what the elephant jumps over. It stands on the
// elephant's line; the elephant is drawn after it and always in front (NoDepthWrites).
void draw_hoop_on_drum(const core::circus::Hoop& hoop, Props& /*props*/)
{
    const NoDepthWrites flat;
    draw_circus_drum(Vector3{static_cast<float>(hoop.x), 0.0f, 0.0f}, drum_radius,
                     static_cast<float>(hoop.bottom()));
}

} // namespace ce::render::circus
