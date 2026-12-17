#include "render/minigames/circus/scene.hpp"

#include "render/camera.hpp"
#include "render/minigames/circus/elephant_view.hpp"
#include "render/minigames/circus/locations/location.hpp"
#include "render/minigames/circus/object_views.hpp"
#include "render/minigames/common/stage.hpp"

#include <raylib.h>

#include <cmath>

namespace ce::render::circus
{

namespace
{

// The camera looks a little ahead of the elephant, so the next hoop comes into view early.
constexpr float look_ahead = 3.0f;
// Above the tent wall: the dark top of the tent.
constexpr Color background{70, 24, 30, 255};
// Objects farther than this from the middle of the screen are out of sight and not drawn.
constexpr double visible_half_width = 16.0;
// The elephant and everything on its path stand on this line (CEL-00126).
constexpr StageLine stage{0.0f};

} // namespace

void draw_scene(const core::circus::World& world, const GameModel* elephant, Props& props,
                double alpha)
{
    const core::circus::LevelData& level = world.level();
    const core::circus::Elephant shown =
        core::circus::blend(world.previous_elephant(), world.elephant(), alpha);
    const double focus_x = shown.x + look_ahead;
    const Camera3D camera = side_camera(static_cast<float>(focus_x));

    ClearBackground(background);
    BeginMode3D(camera);
    if (const LocationView* location = find_location(level.location))
    {
        const PlaceContext place{props.audience, static_cast<float>(focus_x), world.time(), stage};
        location->draw(level, place);
    }
    {
        const OnStageLine on_stage(stage);
        // The obstacles first: the drum and the feather write no depth, the elephant is in front.
        for (const core::circus::LevelObject& object : level.objects)
        {
            if (std::abs(core::circus::object_x(object) - focus_x) <= visible_half_width)
            {
                draw_object(object, props);
            }
        }
        draw_elephant(shown, elephant, world.time());
    }
    EndMode3D();
}

} // namespace ce::render::circus
