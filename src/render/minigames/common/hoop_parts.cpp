#include "render/minigames/common/hoop_parts.hpp"

#include "render/minigames/common/stage.hpp"
#include "render/palette.hpp"
#include "render/soft_shapes.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <cmath>
#include <initializer_list>

namespace ce::render
{

namespace
{

// The ring is one tube: few enough triangles to draw ten hoops every frame (CEL-00069).
constexpr int ring_segments = 48;
constexpr int tube_sides = 6;
constexpr float ring_thickness = 0.06f;
constexpr float pole_radius = 0.04f;
// The ring's shadow on the line under it (CEL-00133): thin along x, as wide as the ring.
constexpr float ring_shadow_half_width = 0.18f;
// Red and white felt stripes with yellow stars, a green pole on a grey felt stone: the
// picture Polina chose (CEL-00115).
constexpr int stripe_segments = 4;
constexpr float star_radius = 0.028f;
constexpr Color hoop_color = palette::red;
constexpr Color stripe_color = palette::white;
constexpr Color star_color = palette::star;
constexpr Color pole_color{122, 186, 84, 255};
constexpr Color base_color{150, 150, 158, 255};

// A point of the tube: angle a around the ring, angle b around the tube.
Vector3 ring_point(float x, float cy, float r, float a, float b)
{
    const float out = r + ring_thickness * std::cos(b);
    return Vector3{x + ring_thickness * std::sin(b), cy + out * std::sin(a), out * std::cos(a)};
}

// Out of the tube at that point.
Vector3 ring_normal(float a, float b)
{
    return Vector3{std::sin(b), std::cos(b) * std::sin(a), std::cos(b) * std::cos(a)};
}

} // namespace

void draw_circus_ring(float x, float cy, float r)
{
    // The ring stands across the path (in the y-z plane) so the hero passes through it.
    rlCheckRenderBatchLimit(ring_segments * tube_sides * 6);
    const SoftLight light;
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < ring_segments; ++i)
    {
        const Color colour = (i / stripe_segments) % 2 == 0 ? hoop_color : stripe_color;
        const float a0 = 2.0f * PI * static_cast<float>(i) / ring_segments;
        const float a1 = 2.0f * PI * static_cast<float>(i + 1) / ring_segments;
        for (int j = 0; j < tube_sides; ++j)
        {
            const float b0 = 2.0f * PI * static_cast<float>(j) / tube_sides;
            const float b1 = 2.0f * PI * static_cast<float>(j + 1) / tube_sides;
            const auto put = [&](float a, float b)
            { light.vertex(ring_point(x, cy, r, a, b), ring_normal(a, b), colour); };
            put(a0, b0);
            put(a1, b0);
            put(a1, b1);
            put(a0, b0);
            put(a1, b1);
            put(a0, b1);
        }
    }
    rlEnd();

    // A star on both sides of every white stripe.
    for (int i = stripe_segments; i < ring_segments; i += 2 * stripe_segments)
    {
        const float a = 2.0f * PI * (static_cast<float>(i) + stripe_segments / 2.0f) /
                        ring_segments;
        for (const float side : {PI / 2.0f, -PI / 2.0f})
        {
            soft_sphere(ring_point(x, cy, r, a, side), star_radius, star_color, 8);
        }
    }
}

void draw_ring_pole(float x, float cy, float r)
{
    const float pole_z = -(r + 0.3f);
    soft_cylinder(Vector3{x, 0.0f, pole_z}, Vector3{x, cy, pole_z}, pole_radius, pole_radius,
                  pole_color, 8);
    soft_cylinder(Vector3{x, cy, pole_z}, Vector3{x, cy, -r}, pole_radius, pole_radius,
                  pole_color, 8);
    soft_cylinder(Vector3{x, 0.0f, pole_z}, Vector3{x, 0.12f, pole_z}, 0.25f, 0.2f, base_color,
                  14);
}

void draw_ring_on_stand(float x, float cy, float r)
{
    draw_floor_shadow(x, ring_shadow_half_width, r);
    draw_circus_ring(x, cy, r);
    draw_ring_pole(x, cy, r);
}

} // namespace ce::render
