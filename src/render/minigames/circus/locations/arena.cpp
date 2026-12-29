#include "render/minigames/circus/locations/location.hpp"

#include "render/minigames/common/circus_hall.hpp"

#include <algorithm>
#include <variant>

namespace ce::render::circus
{

// The circus hall around the ring (CEL-00113), metre marks on the sand and the finish line.
void draw_arena(const core::circus::LevelData& level, const PlaceContext& context)
{
    const float length = static_cast<float>(level.length);
    draw_circus_hall(context.props.audience,
                     HallView{1.0f, 0.0f, length, context.focus_x, context.time, context.cheer});
    // The white finish line, unless the level ends on a podium or the fallen clown.
    const bool podium = level.clown.has_value() || std::any_of(level.objects.begin(), level.objects.end(),
                                    [](const core::circus::LevelObject& object)
                                    {
                                        return std::holds_alternative<core::circus::Podium>(object);
                                    });
    const OnStageLine on_stage(context.stage);
    draw_distance_marks(length, !podium);
}

} // namespace ce::render::circus
