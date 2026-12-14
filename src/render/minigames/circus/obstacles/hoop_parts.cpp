#include "render/minigames/circus/obstacles/obstacle.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <cmath>

namespace ce::render::circus
{

namespace
{

// The ring is one tube: few enough triangles to draw ten hoops every frame (CEL-00069).
constexpr int ring_segments = 48;
constexpr int tube_sides = 6;
constexpr float ring_thickness = 0.06f;
constexpr float pole_radius = 0.04f;
// Red and white felt stripes with yellow stars, a green pole on a grey felt stone: the
// picture Polina chose (CEL-00115).
constexpr int stripe_segments = 4;
constexpr float star_radius = 0.028f;
constexpr Color hoop_color{226, 50, 43, 255};
constexpr Color stripe_color{251, 248, 240, 255};
constexpr Color star_color{250, 214, 60, 255};
constexpr Color pole_color{122, 186, 84, 255};
constexpr Color base_color{150, 150, 158, 255};

// A point of the tube: angle a around the ring, angle b around the tube.
Vector3 ring_point(float x, float cy, float r, float a, float b)
{
    const float out = r + ring_thickness * std::cos(b);
    return Vector3{x + ring_thickness * std::sin(b), cy + out * std::sin(a), out * std::cos(a)};
}

} // namespace

void draw_ring(const core::circus::Hoop& hoop)
{
    // The ring stands across the path (in the y-z plane) so the elephant passes through it.
    const float x = static_cast<float>(hoop.x);
    const float cy = static_cast<float>(hoop.height);
    const float r = static_cast<float>(hoop.radius);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < ring_segments; ++i)
    {
        const Color colour = (i / stripe_segments) % 2 == 0 ? hoop_color : stripe_color;
        rlColor4ub(colour.r, colour.g, colour.b, colour.a);
        const float a0 = 2.0f * PI * static_cast<float>(i) / ring_segments;
        const float a1 = 2.0f * PI * static_cast<float>(i + 1) / ring_segments;
        for (int j = 0; j < tube_sides; ++j)
        {
            const float b0 = 2.0f * PI * static_cast<float>(j) / tube_sides;
            const float b1 = 2.0f * PI * static_cast<float>(j + 1) / tube_sides;
            const Vector3 p00 = ring_point(x, cy, r, a0, b0);
            const Vector3 p01 = ring_point(x, cy, r, a0, b1);
            const Vector3 p10 = ring_point(x, cy, r, a1, b0);
            const Vector3 p11 = ring_point(x, cy, r, a1, b1);
            for (const Vector3& p : {p00, p10, p11, p00, p11, p01})
            {
                rlVertex3f(p.x, p.y, p.z);
            }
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
            DrawSphere(ring_point(x, cy, r, a, side), star_radius, star_color);
        }
    }
}

void draw_pole(const core::circus::Hoop& hoop)
{
    const float x = static_cast<float>(hoop.x);
    const float cy = static_cast<float>(hoop.height);
    const float r = static_cast<float>(hoop.radius);
    const float pole_z = -(r + 0.3f);
    DrawCylinderEx(Vector3{x, 0.0f, pole_z}, Vector3{x, cy, pole_z}, pole_radius, pole_radius, 8,
                   pole_color);
    DrawCylinderEx(Vector3{x, cy, pole_z}, Vector3{x, cy, -r}, pole_radius, pole_radius, 8,
                   pole_color);
    DrawCylinder(Vector3{x, 0.0f, pole_z}, 0.25f, 0.2f, 0.12f, 14, base_color);
}

} // namespace ce::render::circus
