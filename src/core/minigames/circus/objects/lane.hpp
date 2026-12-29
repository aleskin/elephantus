#pragma once

#include "core/text/kv_file.hpp"

#include <string_view>

namespace ce::core::circus
{

// Owner (2026-12-29, CEL-00027): the street has three lanes, like rails side by side.
inline constexpr int near_lane = -1; // nearer to the player
inline constexpr int middle_lane = 0;
inline constexpr int far_lane = 1; // nearer to the houses

// Is somebody `across` the street on this lane? Halfway between two - on both.
bool on_lane(double across, int lane);

// near, middle or far; anything else is an error in the line of the key.
int parse_lane(const KvEntry& entry);

} // namespace ce::core::circus
