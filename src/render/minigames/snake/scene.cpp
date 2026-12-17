#include "render/minigames/snake/scene.hpp"

#include "render/minigames/common/circus_hall.hpp"
#include "render/minigames/common/feather.hpp"
#include "render/minigames/common/felt.hpp"
#include "render/minigames/common/hoop_parts.hpp"
#include "render/minigames/common/stage.hpp"
#include "render/minigames/snake/pair_view.hpp"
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
constexpr float distance = 5.6f;
constexpr float eye_height = 1.6f;
constexpr float look_height = 0.8f;
constexpr float field_of_view = 45.0f;
constexpr float look_ahead = 3.0f;
constexpr double visible_half_width = 10.0;

// Above the tent wall: the dark top of the tent.
constexpr Color background{70, 24, 30, 255};
// The pair is small: so is its circus hall (CEL-00113).
constexpr float hall_scale = 0.55f;
// The pair and everything on its path stand on this line (CEL-00126).
constexpr StageLine stage{0.0f};
// Polina's palette (art/style.md); the black edge is her felt-tip contour.
// TODO(CEL-00092): how the obstacles look is Polina's call.
constexpr Color post_colour{251, 248, 240, 255};
constexpr Color bar_colour{244, 210, 60, 255};
// See-through, so the pair is seen when it goes under.
constexpr Color curtain_colour{138, 79, 194, 170};
constexpr int podium_bands = 5;
constexpr float obstacle_depth = 1.2f;
constexpr float post_size = 0.08f;
constexpr float feather_height = 0.62f;
constexpr float feather_gap = 0.03f;
constexpr float feather_bob = 0.04f;

Camera3D camera_at(float focus_x)
{
    Camera3D camera{};
    camera.position = Vector3{focus_x, eye_height, distance};
    camera.target = Vector3{focus_x, look_height, 0.0f};
    camera.up = Vector3{0.0f, 1.0f, 0.0f};
    camera.fovy = field_of_view;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}

void block(float x, float bottom, float top, float width, float depth, Color colour)
{
    const Vector3 centre{x, (bottom + top) / 2.0f, 0.0f};
    soft_cube(centre, Vector3{width, top - bottom, depth}, colour);
}

void posts(float x, float top)
{
    for (const float z : {obstacle_depth / 2.0f, -obstacle_depth / 2.0f})
    {
        const Vector3 centre{x, top / 2.0f, z};
        soft_cube(centre, Vector3{post_size, top, post_size}, post_colour);
    }
}

void draw_hall(const core::snake::LevelData& level, SpriteSet& audience, float focus_x,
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
        draw_circus_ring(x, centre, radius);
        draw_ring_pole(x, centre, radius);
        return;
    }
    if (obstacle.place == Place::Low)
    {
        // Owner (2026-12-16): what the elephant jumps over, the pair flies over too.
        draw_drum_on_path(x, static_cast<float>(obstacle.width()) / 2.0f,
                          static_cast<float>(Obstacle::low_height));
        return;
    }
    if (obstacle.place == Place::Top && obstacle.look == Look::Feather)
    {
        // Owner (2026-12-16): the magic feather flies (CEL-00110) - no posts, no curtain; it
        // bobs a little, never lower than where the pair ducks under it.
        const float bob = feather_bob * (1.0f + std::sin(static_cast<float>(time) * 2.5f));
        const float bottom = static_cast<float>(Obstacle::top_bottom) + feather_gap + bob;
        draw_magic_feather(props.feather, Vector3{x, bottom, 0.0f}, feather_height);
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
        block(x, static_cast<float>(Obstacle::bar.bottom), static_cast<float>(Obstacle::bar.top),
              width, obstacle_depth, bar_colour);
        block(x, static_cast<float>(Obstacle::gate_top), ceiling, width, obstacle_depth,
              curtain_colour);
        return;
    }
    if (obstacle.place == Place::Top && obstacle.look != Look::Feather)
    {
        // A curtain hanging low: duck under it.
        posts(x, ceiling);
        block(x, static_cast<float>(Obstacle::top_bottom), ceiling, width, obstacle_depth,
              curtain_colour);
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

void draw_scene(const core::snake::World& world, Props& props, double alpha)
{
    const core::snake::LevelData& level = world.level();
    const core::snake::Pair shown = blend(world.previous_pair(), world.pair(), alpha);
    const double focus_x = shown.x + look_ahead;

    ClearBackground(background);
    BeginMode3D(camera_at(static_cast<float>(focus_x)));
    draw_hall(level, props.audience, static_cast<float>(focus_x), world.time());
    {
        const OnStageLine on_stage(stage);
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
        draw_pair(shown, level.start_x, world.time(), world.tunables().join_time);
        for (const Obstacle& obstacle : level.obstacles)
        {
            if (seen(obstacle))
            {
                draw_over_pair(obstacle);
            }
        }
    }
    EndMode3D();
}

} // namespace ce::render::snake
