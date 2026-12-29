#include "render/minigames/circus/locations/location.hpp"

#include <array>

namespace ce::render::circus
{

namespace
{

constexpr std::array<LocationView, 2> locations = {{
    {"arena", &draw_arena},
    {core::circus::street_location, &draw_street},
}};

} // namespace

const LocationView* find_location(std::string_view name)
{
    for (const LocationView& location : locations)
    {
        if (location.name == name)
        {
            return &location;
        }
    }
    return nullptr;
}

} // namespace ce::render::circus
