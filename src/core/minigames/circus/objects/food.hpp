#pragma once

#include "core/text/kv_file.hpp"

#include <string>
#include <string_view>

namespace ce::core::circus
{

// Owner (2026-12-29, CEL-00027): the street has three lanes, like rails side by side.
inline constexpr int near_lane = -1; // nearer to the player
inline constexpr int middle_lane = 0;
inline constexpr int far_lane = 1; // nearer to the houses

// Food on the street: what lies on the lane is eaten by walking over it, what hangs - only in a
// jump. The points of the street are for food.
struct Food
{
    // How far the middle of the elephant's body reaches for it.
    static constexpr double reach = 1.0;

    double x = 0.0;
    int lane = middle_lane;
    bool hangs = false;
    std::string look = "banana";

    // Its middle over the floor; what hangs is at the same height over the top of any jump.
    double height(double jump_height) const;
};

bool is_known_food(std::string_view look);

// [food] section: x (required), lane = near | middle | far, hangs = yes | no,
// look = banana | apple | burger.
Food parse_food(const KvSection& section);

} // namespace ce::core::circus
