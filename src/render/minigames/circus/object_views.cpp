#include "render/minigames/circus/object_views.hpp"

#include "render/minigames/circus/obstacles/obstacle.hpp"
#include "render/minigames/common/felt.hpp"
#include "render/soft_shapes.hpp"

#include <raylib.h>

#include <algorithm>

namespace ce::render::circus
{

namespace
{

// Red and white felt bands, a gold top and a yellow star, as in the picture (CEL-00115).
constexpr Color podium_red{226, 50, 43, 255};
constexpr Color podium_white{251, 248, 240, 255};
constexpr Color podium_top_color{244, 210, 60, 255};
constexpr Color star_color{250, 214, 60, 255};
constexpr float podium_depth = 2.0f;
constexpr float podium_top = 0.06f;
constexpr int podium_bands = 7;

template <typename... Ts> struct Overloaded : Ts...
{
    using Ts::operator()...;
};

} // namespace

void draw_object(const core::circus::LevelObject& object, Props& props)
{
    std::visit(
        Overloaded{
            [&props](const core::circus::Hoop& hoop)
            {
                draw_hoop(hoop, props);
            },
            [&props](const core::circus::Podium& podium)
            {
                draw_podium(podium, props);
            },
        },
        object);
}

void draw_hoop(const core::circus::Hoop& hoop, Props& props)
{
    const HoopLook* look = find_hoop_look(hoop.look);
    if (look == nullptr)
    {
        look = find_hoop_look("stand");
    }
    look->draw(hoop, props);
}

void draw_podium(const core::circus::Podium& podium, Props& props)
{
    // The finish of the level: the striped circus box with the cup on top.
    const float x = static_cast<float>(podium.x);
    const float w = static_cast<float>(podium.width);
    const float h = static_cast<float>(podium.height);
    draw_banded_box(Vector3{x, 0.0f, 0.0f}, Vector3{w, h - podium_top, podium_depth},
                    podium_bands, podium_red, podium_white);
    soft_cube(Vector3{x, h - podium_top / 2.0f, 0.0f},
              Vector3{w + 0.1f, podium_top, podium_depth + 0.1f}, podium_top_color);
    const float star = std::min(w, h) * 0.3f;
    draw_star(Vector3{x, h / 2.0f, podium_depth / 2.0f + 0.01f}, star, star_color);
    draw_cup(props, Vector3{x, h, 0.0f}, podium_depth);
}

} // namespace ce::render::circus
