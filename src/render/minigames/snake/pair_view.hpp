#pragma once

#include "core/minigames/snake/world/pair.hpp"

namespace ce::render::snake
{

// Where the parrot's perch stands at the start, left of the coiled snake.
inline constexpr double perch_offset = 1.4;
inline constexpr float perch_height = 1.0f;

// The pair between two logic steps: positions move evenly, the state is the newer one.
core::snake::Pair blend(const core::snake::Pair& previous, const core::snake::Pair& current,
                        double alpha);

// The snake and the parrot from simple blocks (owner, 2026-12-02: Minecraft-like parts,
// Polina's drawings go on them later). `start_x` - where the snake lies coiled; `time` - for
// the hump and the wings; `join_time` - how long the parrot flies down onto the snake.
void draw_pair(const core::snake::Pair& pair, double start_x, double time, double join_time);

} // namespace ce::render::snake
