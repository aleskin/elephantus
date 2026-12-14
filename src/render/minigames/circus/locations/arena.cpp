#include "render/minigames/circus/locations/location.hpp"

#include "render/minigames/common/circus_hall.hpp"

#include <raylib.h>

#include <algorithm>
#include <variant>

namespace ce::render::circus
{

namespace
{

constexpr float marker_step = 5.0f;
constexpr Color marker_colour{214, 160, 92, 255};

} // namespace

// The circus hall around the ring (CEL-00113), metre marks on the sand and the finish line.
void draw_arena(const core::circus::LevelData& level, const PlaceContext& context)
{
    const float length = static_cast<float>(level.length);
    draw_circus_hall(context.audience, HallView{1.0f, 0.0f, length, context.focus_x, context.time});

    for (float x = 0.0f; x <= length + 0.01f; x += marker_step)
    {
        DrawCube(Vector3{x, 0.005f, 1.0f}, 0.06f, 0.01f, 0.6f, marker_colour);
    }
    // The white finish line, unless the level ends on a podium.
    const bool podium = std::any_of(level.objects.begin(), level.objects.end(),
                                    [](const core::circus::LevelObject& object)
                                    {
                                        return std::holds_alternative<core::circus::Podium>(object);
                                    });
    if (!podium)
    {
        DrawCube(Vector3{length, 0.01f, 0.0f}, 0.15f, 0.02f, 4.0f, WHITE);
    }
}

} // namespace ce::render::circus
