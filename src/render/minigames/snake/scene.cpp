#include "render/minigames/snake/scene.hpp"

#include "render/camera.hpp"
#include "render/minigames/common/circus_hall.hpp"
#include "render/minigames/common/feather.hpp"
#include "render/minigames/common/felt.hpp"
#include "render/minigames/common/hoop_parts.hpp"
#include "render/minigames/common/stage.hpp"
#include "render/minigames/snake/pair_view.hpp"
#include "render/palette.hpp"
#include "render/soft_shapes.hpp"

#include <raylib.h>

#include <algorithm>
#include <cmath>

namespace ce::render::snake
{

namespace
{

using core::snake::Look;
using core::snake::Obstacle;
using core::snake::Place;

// The pair is small: the camera comes closer than for the elephant.
constexpr CameraShot shot{5.6f, 1.6f, 0.8f};
constexpr float look_ahead = 3.0f;
constexpr double visible_half_width = 10.0;

// Above the tent wall: the dark top of the tent.
constexpr Color background = palette::tent_top;
// The pair is small: so is its circus hall (CEL-00113).
constexpr float hall_scale = 0.55f;
// The pair and everything on its path stand on this line (CEL-00126).
constexpr StageLine stage{0.0f};
// TODO(CEL-00092): how the obstacles look is Polina's call; for now the red and white circus
// barrier (owner, 2026-12-21, CEL-00135).
constexpr int podium_bands = 5;
constexpr float obstacle_depth = 1.2f;
constexpr float post_size = 0.08f;
constexpr float feather_height = 0.62f;
// Over the parrot on the snake: the "+10" flies up from here (CEL-00137).
constexpr float points_anchor_height = 1.4f;
constexpr float feather_gap = 0.03f;
constexpr float feather_bob = 0.04f;
// The pair's shadow on the line (CEL-00133).
constexpr float pair_shadow_half_width = 0.45f;
constexpr float pair_shadow_half_depth = 0.22f;

void posts(float x, float top)
{
    for (const float z : {obstacle_depth / 2.0f, -obstacle_depth / 2.0f})
    {
        draw_striped_post(Vector3{x, 0.0f, z}, top, post_size / 2.0f);
    }
}

void draw_hall(const core::snake::LevelData& level, Audience& audience, float focus_x,
               double time)
{
    const float length = static_cast<float>(level.length);
    draw_circus_hall(audience, HallView{hall_scale, 0.0f, length, focus_x, time});
}

// What the pair passes in front of, drawn before it: the drum and the feather write no depth
// (the pair is always seen in front of them), the ring keeps depth - the pair flies through it.
void draw_behind_pair(const Obstacle& obstacle, Props& props, double time)
{
    const float x = static_cast<float>(obstacle.x);
    if (obstacle.place == Place::Low && obstacle.look == Look::Ring)
    {
        // Owner (2026-12-17): the elephant's ring.
        const float centre = static_cast<float>(Obstacle::ring_centre);
        const float radius = static_cast<float>(Obstacle::ring_radius);
        draw_ring_on_stand(x, centre, radius);
        return;
    }
    if (obstacle.place == Place::Low)
    {
        // Owner (2026-12-16): what the elephant jumps over, the pair flies over too.
        draw_drum_on_path(props, x, static_cast<float>(obstacle.width()) / 2.0f,
                          static_cast<float>(Obstacle::low_height));
        return;
    }
    if (obstacle.place == Place::Top && obstacle.look == Look::Feather)
    {
        // Owner (2026-12-16): the magic feather flies (CEL-00110) - no posts, no curtain; it
        // bobs a little, never lower than where the pair ducks under it.
        const float bob = feather_bob * (1.0f + std::sin(static_cast<float>(time) * 2.5f));
        const float bottom = static_cast<float>(Obstacle::top_bottom) + feather_gap + bob;
        draw_feather_on_line(props.feather, x, bottom, feather_height);
    }
}

// What stands across the path, drawn after the pair: the curtains are see-through.
void draw_over_pair(const Obstacle& obstacle)
{
    const float x = static_cast<float>(obstacle.x);
    const float width = static_cast<float>(obstacle.width());
    const float ceiling = static_cast<float>(Obstacle::ceiling);
    if (obstacle.place == Place::Middle)
    {
        // A bar between two posts; above it the gate is closed by a curtain.
        posts(x, ceiling);
        const float bar_bottom = static_cast<float>(Obstacle::bar.bottom);
        const float bar_top = static_cast<float>(Obstacle::bar.top);
        draw_striped_bar(Vector3{x, (bar_bottom + bar_top) / 2.0f, 0.0f}, obstacle_depth,
                         (bar_top - bar_bottom) / 2.0f);
        draw_striped_curtain(x, static_cast<float>(Obstacle::gate_top), ceiling, width,
                             obstacle_depth);
        return;
    }
    if (obstacle.place == Place::Top && obstacle.look != Look::Feather)
    {
        // A curtain hanging low: duck under it.
        posts(x, ceiling);
        draw_striped_curtain(x, static_cast<float>(Obstacle::top_bottom), ceiling, width,
                             obstacle_depth);
    }
}

void draw_podium(const core::snake::Podium& podium, Props& props)
{
    // Owner (2026-12-16): the snake lost its head on the podium - its front face must not stand
    // far ahead of the path; draw_circus_podium puts it at path_front.
    draw_circus_podium(props, static_cast<float>(podium.x),
                       Vector3{static_cast<float>(podium.width),
                               static_cast<float>(podium.height), obstacle_depth},
                       podium_bands);
}

} // namespace

Vector2 draw_scene(const core::snake::World& world, Props& props, double alpha)
{
    const core::snake::LevelData& level = world.level();
    const core::snake::Pair shown = blend(world.previous_pair(), world.pair(), alpha);
    const double focus_x = shown.x + look_ahead;

    const Camera3D camera = side_camera(static_cast<float>(focus_x), shot);

    ClearBackground(background);
    BeginMode3D(camera);
    draw_hall(level, props.audience, static_cast<float>(focus_x), world.time());
    {
        const OnStageLine on_stage(stage);
        const FeltCloth felt(props.felt);
        draw_distance_marks(static_cast<float>(level.length), !level.podium);
        if (level.podium)
        {
            draw_podium(*level.podium, props);
        }
        const auto seen = [focus_x](const Obstacle& obstacle)
        { return std::abs(obstacle.x - focus_x) <= visible_half_width; };
        for (const Obstacle& obstacle : level.obstacles)
        {
            if (seen(obstacle))
            {
                draw_behind_pair(obstacle, props, world.time());
            }
        }
        draw_floor_shadow(static_cast<float>(shown.x), pair_shadow_half_width,
                          pair_shadow_half_depth);
        draw_pair(shown, props, level.start_x, world.time(), world.tunables().join_time);
        for (const Obstacle& obstacle : level.obstacles)
        {
            if (seen(obstacle))
            {
                draw_over_pair(obstacle);
            }
        }
    }
    EndMode3D();
    return GetWorldToScreen(Vector3{static_cast<float>(shown.x),
                                    static_cast<float>(shown.y) + points_anchor_height, 0.0f},
                            camera);
}

} // namespace ce::render::snake
