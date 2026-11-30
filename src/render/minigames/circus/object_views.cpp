#include "render/minigames/circus/object_views.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>

namespace ce::render::circus
{

namespace
{

// The ring is one tube: few enough triangles to draw ten hoops every frame (CEL-00069).
constexpr int ring_segments = 48;
constexpr int tube_sides = 6;
constexpr float ring_thickness = 0.06f;
constexpr float stand_radius = 0.04f;
constexpr Color hoop_color{200, 200, 200, 255};
constexpr Color stand_color{120, 120, 120, 255};
constexpr Color podium_color{200, 60, 70, 255};
constexpr Color podium_top_color{250, 204, 80, 255};
constexpr float podium_depth = 2.0f;
constexpr float podium_top = 0.06f;
// A circus drum on the floor under the ring, a stand-in for future obstacles (clown, lion,
// CEL-00078). Only the picture: the elephant still has to jump through the ring (CEL-00077).
constexpr float drum_radius = 0.4f;
constexpr float drum_height = 0.55f;
constexpr float drum_rim = 0.06f;
constexpr int drum_slices = 16;
constexpr Color drum_color{70, 110, 210, 255};
constexpr Color drum_rim_color{250, 204, 80, 255};

template <typename... Ts> struct Overloaded : Ts...
{
    using Ts::operator()...;
};

// A point of the tube: angle a around the ring, angle b around the tube.
Vector3 ring_point(float x, float cy, float r, float a, float b)
{
    const float out = r + ring_thickness * std::cos(b);
    return Vector3{x + ring_thickness * std::sin(b), cy + out * std::sin(a), out * std::cos(a)};
}

void draw_ring(float x, float cy, float r)
{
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

void draw_drum(float x, float height)
{
    if (height <= 2.0f * drum_rim)
    {
        return;
    }
    DrawCylinder(Vector3{x, 0.0f, 0.0f}, drum_radius, drum_radius, height, drum_slices, drum_color);
    DrawCylinder(Vector3{x, 0.0f, 0.0f}, drum_radius + 0.02f, drum_radius + 0.02f, drum_rim,
                 drum_slices, drum_rim_color);
    DrawCylinder(Vector3{x, height - drum_rim, 0.0f}, drum_radius + 0.02f, drum_radius + 0.02f,
                 drum_rim, drum_slices, drum_rim_color);
}

} // namespace

void draw_object(const core::circus::LevelObject& object)
{
    std::visit(
        Overloaded{
            [](const core::circus::Hoop& hoop)
            {
                draw_hoop(hoop);
            },
            [](const core::circus::Podium& podium)
            {
                draw_podium(podium);
            },
        },
        object);
}

void draw_hoop(const core::circus::Hoop& hoop)
{
    // The ring stands across the path (in the y-z plane) so the elephant passes through it.
    const float x = static_cast<float>(hoop.x);
    const float cy = static_cast<float>(hoop.height);
    const float r = static_cast<float>(hoop.radius);

    draw_ring(x, cy, r);

    const float stand_z = -(r + 0.3f);
    DrawCylinderEx(Vector3{x, 0.0f, stand_z}, Vector3{x, cy, stand_z}, stand_radius, stand_radius,
                   8, stand_color);
    DrawCylinderEx(Vector3{x, cy, stand_z}, Vector3{x, cy, -r}, stand_radius, stand_radius, 8,
                   stand_color);
    DrawCylinder(Vector3{x, 0.0f, stand_z}, 0.25f, 0.25f, 0.05f, 12, stand_color);

    draw_drum(x, std::min(drum_height, cy - r - 0.05f));
}

void draw_podium(const core::circus::Podium& podium)
{
    // A red circus box with a yellow top, the finish of the level.
    const float x = static_cast<float>(podium.x);
    const float w = static_cast<float>(podium.width);
    const float h = static_cast<float>(podium.height);
    DrawCube(Vector3{x, (h - podium_top) / 2.0f, 0.0f}, w, h - podium_top, podium_depth,
             podium_color);
    DrawCubeWires(Vector3{x, (h - podium_top) / 2.0f, 0.0f}, w, h - podium_top, podium_depth,
                  podium_top_color);
    DrawCube(Vector3{x, h - podium_top / 2.0f, 0.0f}, w + 0.1f, podium_top, podium_depth + 0.1f,
             podium_top_color);
}

} // namespace ce::render::circus
