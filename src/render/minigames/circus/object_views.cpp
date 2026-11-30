#include "render/minigames/circus/object_views.hpp"

#include "render/minigames/circus/obstacles/obstacle.hpp"

#include <raylib.h>

namespace ce::render::circus
{

namespace
{

constexpr Color podium_color{200, 60, 70, 255};
constexpr Color podium_top_color{250, 204, 80, 255};
constexpr float podium_depth = 2.0f;
constexpr float podium_top = 0.06f;

template <typename... Ts> struct Overloaded : Ts...
{
    using Ts::operator()...;
};

} // namespace

void draw_object(const core::circus::LevelObject& object)
{
    std::visit(
        Overloaded{
            [](const core::circus::Hoop& hoop)
            {
                draw_hoop(hoop);
            },
            [](const core::circus::Podium& podium)
            {
                draw_podium(podium);
            },
        },
        object);
}

void draw_hoop(const core::circus::Hoop& hoop)
{
    const HoopLook* look = find_hoop_look(hoop.look);
    if (look == nullptr)
    {
        look = find_hoop_look("stand");
    }
    look->draw(hoop);
}

void draw_podium(const core::circus::Podium& podium)
{
    // A red circus box with a yellow top, the finish of the level.
    const float x = static_cast<float>(podium.x);
    const float w = static_cast<float>(podium.width);
    const float h = static_cast<float>(podium.height);
    DrawCube(Vector3{x, (h - podium_top) / 2.0f, 0.0f}, w, h - podium_top, podium_depth,
             podium_color);
    DrawCubeWires(Vector3{x, (h - podium_top) / 2.0f, 0.0f}, w, h - podium_top, podium_depth,
                  podium_top_color);
    DrawCube(Vector3{x, h - podium_top / 2.0f, 0.0f}, w + 0.1f, podium_top, podium_depth + 0.1f,
             podium_top_color);
}

} // namespace ce::render::circus
