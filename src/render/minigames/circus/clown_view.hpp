#pragma once

#include "core/minigames/circus/world/world.hpp"
#include "render/minigames/common/props.hpp"

#include <optional>

namespace ce::render::circus
{

// The fight with the clown (CEL-00138), drawn inside the stage line before the elephant. The
// felt clown of assets/sprites/clown walks `ahead` of the elephant: 01 - whole, pointing at it;
// 02 - one leg hit, he limps; 03 - two legs, he hops; 04 - down, lying where the podium is.
// Without pictures - a red-and-white column.
void draw_clown(const core::circus::World& world, double elephant_x, Props& props, double time);

// The hoops of the fight: the ones not thrown yet are not seen, a fresh one flies from the
// clown's hand to its place on the line. On the street - only the ones on `lane`.
void draw_thrown_hoops(const core::circus::World& world, double elephant_x, Props& props,
                       double focus_x, std::optional<int> lane = std::nullopt);

// The street: what the elephant ran into flies off its lane, turning over.
void draw_knocked(const core::circus::Knocked& knocked, Props& props);

} // namespace ce::render::circus
