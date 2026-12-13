#include "render/minigames/circus/obstacles/obstacle.hpp"

#include <array>

namespace ce::render::circus
{

namespace
{

constexpr std::array<HoopLook, 3> looks = {{
    {"stand", &draw_hoop_on_stand},
    {"drum", &draw_hoop_on_drum},
    {core::circus::Hoop::feather_look, &draw_hoop_with_feather},
}};

} // namespace

const HoopLook* find_hoop_look(std::string_view name)
{
    for (const HoopLook& look : looks)
    {
        if (look.name == name)
        {
            return &look;
        }
    }
    return nullptr;
}

} // namespace ce::render::circus
