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
constexpr Color hoop_color{200, 200, 200, 255};
constexpr Color pole_color{120, 120, 120, 255};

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
    rlColor4ub(hoop_color.r, hoop_color.g, hoop_color.b, hoop_color.a);
    for (int i = 0; i < ring_segments; ++i)
    {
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
    DrawCylinder(Vector3{x, 0.0f, pole_z}, 0.25f, 0.25f, 0.05f, 12, pole_color);
}

} // namespace ce::render::circus
