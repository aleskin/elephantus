#include "render/minigames/circus/object_views.hpp"

#include "render/minigames/circus/obstacles/obstacle.hpp"
#include "render/minigames/common/felt.hpp"
#include "render/minigames/common/stage.hpp"
#include "render/palette.hpp"
#include "render/soft_shapes.hpp"

#include <raylib.h>

#include <cmath>
#include <cstddef>
#include <vector>

namespace ce::render::circus
{

namespace
{

constexpr float podium_depth = 2.0f;
constexpr int podium_bands = 3;
constexpr float food_size = 0.8f;
constexpr float food_sway = 0.08f;
constexpr double food_sway_speed = 2.5;
constexpr float string_end = 0.42f; // over the middle of the food, a little inside its top
constexpr float string_top = 9.0f; // over the top of the screen

} // namespace

void draw_hoop(const core::circus::Hoop& hoop, Props& props)
{
    const HoopLook* look = find_hoop_look(hoop.look);
    if (look == nullptr)
    {
        look = find_hoop_look("stand");
    }
    look->draw(hoop, props);
}

void draw_food(const core::circus::Food& food, double jump_height, double time, Props& props)
{
    const float x = static_cast<float>(food.x);
    const float y = static_cast<float>(food.height(jump_height));
    const float sway =
        food.hangs ? food_sway * std::sin(static_cast<float>(time * food_sway_speed + food.x))
                   : 0.0f;
    draw_floor_shadow(x, food_size * 0.45f, food_size * 0.3f);
    // The elephant walks in front of it.
    const NoDepthWrites flat;
    if (food.hangs)
    {
        const float top = y + food_size * string_end;
        DrawCylinderEx(Vector3{x, string_top, 0.0f}, Vector3{x + sway, top, 0.0f}, 0.015f, 0.015f,
                       5, palette::white);
    }
    const Vector3 feet{x + sway, food.hangs ? y - food_size / 2.0f : 0.0f, 0.0f};
    const std::vector<Texture2D>& pictures = props.food.textures();
    const std::size_t look = food.look == "banana" ? 0 : food.look == "apple" ? 1 : 2;
    if (look < pictures.size())
    {
        draw_picture(pictures[look], feet, food_size, WHITE);
        return;
    }
    soft_sphere(Vector3{feet.x, feet.y + food_size / 2.0f, 0.0f}, food_size / 2.0f,
                look == 0 ? palette::yellow : palette::red);
}

void draw_podium(const core::circus::Podium& podium, Props& props, bool with_cup)
{
    // The finish of the level: the striped circus box with the cup on top.
    draw_circus_podium(
        props, static_cast<float>(podium.x),
        Vector3{static_cast<float>(podium.width), static_cast<float>(podium.height), podium_depth},
        podium_bands, with_cup);
}

} // namespace ce::render::circus
