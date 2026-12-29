#include "render/minigames/circus/scene.hpp"

#include "render/camera.hpp"
#include "render/minigames/circus/clown_view.hpp"
#include "render/minigames/circus/elephant_view.hpp"
#include "render/minigames/circus/locations/location.hpp"
#include "render/minigames/circus/mice_view.hpp"
#include "render/minigames/circus/object_views.hpp"
#include "render/minigames/common/felt.hpp"
#include "render/minigames/common/stage.hpp"
#include "render/palette.hpp"
#include "render/soft_shapes.hpp"

#include <raylib.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace ce::render::circus
{

namespace
{

// The camera looks a little ahead of the elephant, so the next hoop comes into view early.
constexpr float look_ahead = 3.0f;
// Above the tent wall: the dark top of the tent.
constexpr Color background = palette::tent_top;
// Objects farther than this from the middle of the screen are out of sight and not drawn.
constexpr double visible_half_width = 16.0;
// The elephant and everything on its path stand on this line (CEL-00126).
constexpr StageLine stage{0.0f};
// The elephant's shadow on the line (CEL-00133): smaller the higher it jumps.
constexpr float elephant_shadow_half_width = 0.7f;
constexpr float elephant_shadow_half_depth = 0.4f;
constexpr float shadow_shrink_per_metre = 0.25f;
// Over the elephant's head: the "+10" flies up from here (CEL-00137).
constexpr float points_anchor_height = 2.6f;

float shadow_half_width(double y)
{
    const float k = 1.0f - shadow_shrink_per_metre * static_cast<float>(std::max(0.0, y));
    return elephant_shadow_half_width * std::max(0.4f, k);
}

} // namespace

Vector2 draw_scene(const core::circus::World& world, const GameModel* elephant, Props& props,
                   double alpha, bool record_beaten)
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
        const core::circus::Cheer& cheer = world.cheer();
        const PlaceContext place{props.audience, static_cast<float>(focus_x), world.time(), stage,
                                 HallCheer{cheer.spectators, static_cast<float>(cheer.x),
                                           static_cast<float>(cheer.age)}};
        location->draw(level, place);
    }
    const float cup_taken = record_beaten ? record_cup_taken(shown) : 0.0f;
    {
        const OnStageLine on_stage(stage);
        const FeltCloth felt(props.felt);
        // The obstacles first: the drum and the feather write no depth, the elephant is in front.
        draw_clown(world, shown.x, props, world.time());
        draw_thrown_hoops(world, shown.x, props, focus_x);
        const bool clown_down = world.fight() && world.fight()->down;
        if (world.podium() && !clown_down &&
            std::abs(world.podium()->x - focus_x) <= visible_half_width)
        {
            draw_podium(*world.podium(), props, cup_taken <= 0.0f);
        }
        const std::vector<Texture2D>& poses = props.elephant.textures();
        draw_floor_shadow(elephant_feet_x(shown, poses, elephant), shadow_half_width(shown.y),
                          elephant_shadow_half_depth);
        const auto draw_cup = [&]
        {
            draw_record_cup(props, static_cast<float>(world.podium()->x),
                            Vector3{static_cast<float>(shown.x), static_cast<float>(shown.y), 0.0f},
                            cup_taken);
        };
        const bool cup_shown = cup_taken > 0.0f && world.podium();
        // The pictures of the elephant write no depth: the cup behind him is drawn before him.
        if (cup_shown && record_cup_behind(cup_taken))
        {
            draw_cup();
        }
        draw_elephant(shown, poses, elephant, world.time(), cup_shown);
        if (cup_shown && !record_cup_behind(cup_taken))
        {
            draw_cup();
        }
        // In the fight the mice run into the clown's leg and are gone.
        const double mice_end = world.fight() && level.clown && !world.fight()->down
                                    ? shown.x + level.clown->ahead
                                    : std::numeric_limits<double>::infinity();
        draw_mice(world.mice(), props.mice, focus_x, mice_end, world.time());
    }
    EndMode3D();
    return GetWorldToScreen(Vector3{static_cast<float>(shown.x),
                                    static_cast<float>(shown.y) + points_anchor_height, 0.0f},
                            camera);
}

} // namespace ce::render::circus
