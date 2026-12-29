#include "core/minigames/circus/objects/food.hpp"

#include <algorithm>
#include <array>

namespace ce::core::circus
{

namespace
{

constexpr std::array<std::string_view, 3> known_foods = {"banana", "apple", "burger"};
constexpr double lying_height = 0.4;
constexpr double hanging_over_jump = 0.9;

int parse_lane(const KvSection& section)
{
    const std::string lane = section.text("lane", "middle");
    if (lane == "near")
    {
        return near_lane;
    }
    if (lane == "middle")
    {
        return middle_lane;
    }
    if (lane == "far")
    {
        return far_lane;
    }
    throw KvError(section.find("lane")->line, "lane must be near, middle or far");
}

} // namespace

double Food::height(double jump_height) const
{
    return hangs ? jump_height + hanging_over_jump : lying_height;
}

bool is_known_food(std::string_view look)
{
    return std::ranges::find(known_foods, look) != known_foods.end();
}

Food parse_food(const KvSection& section)
{
    Food food;
    food.x = section.require_number("x");
    food.lane = parse_lane(section);
    food.hangs = section.flag("hangs", false);
    food.look = section.text("look", food.look);
    if (!is_known_food(food.look))
    {
        throw KvError(section.find("look")->line, "unknown food '" + food.look + "'");
    }
    return food;
}

} // namespace ce::core::circus
