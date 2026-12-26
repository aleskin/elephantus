#pragma once

#include "core/minigames/snake/world/pair.hpp"
#include "render/minigames/common/props.hpp"

namespace ce::render::snake
{

// Owner (2026-12-17): the perch stands near the audience, a little ahead of the coiled snake, so
// the parrot is seen at the start and flies to the snake towards the screen. z - from the stage
// line (stage.hpp).
inline constexpr double perch_offset = -0.8;
inline constexpr float perch_height = 1.0f;
inline constexpr float perch_z = -1.4f;

// The pair between two logic steps: positions move evenly, the state is the newer one.
core::snake::Pair blend(const core::snake::Pair& previous, const core::snake::Pair& current,
                        double alpha);

// The snake and the parrot: the felt pictures of their poses (owner, 2026-12-26, CEL-00149),
// without them soft round parts. `start_x` - where the snake lies coiled; `time` - for the
// hump and the wings; `join_time` - how long the parrot flies down onto the snake.
void draw_pair(const core::snake::Pair& pair, Props& props, double start_x, double time,
               double join_time);

} // namespace ce::render::snake
