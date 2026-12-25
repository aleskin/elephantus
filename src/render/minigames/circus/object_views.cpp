#include "render/minigames/circus/object_views.hpp"

#include "render/minigames/circus/obstacles/obstacle.hpp"
#include "render/minigames/common/felt.hpp"

#include <raylib.h>

namespace ce::render::circus
{

namespace
{

constexpr float podium_depth = 2.0f;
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
            [](const core::circus::Mice&)
            {
                // The pack is drawn from the world while it runs (mice_view.hpp).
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
    draw_circus_podium(props, static_cast<float>(podium.x),
                       Vector3{static_cast<float>(podium.width),
                               static_cast<float>(podium.height), podium_depth},
                       podium_bands);
}

} // namespace ce::render::circus
