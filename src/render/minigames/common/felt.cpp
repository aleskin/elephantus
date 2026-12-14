#include "render/minigames/common/felt.hpp"

#include <rlgl.h>

#include <cmath>

namespace ce::render
{

namespace
{

constexpr float cup_height = 0.75f;
constexpr Color cup_tint{255, 255, 255, 255};

void quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d)
{
    for (const Vector3& p : {a, b, c, a, c, d})
    {
        rlVertex3f(p.x, p.y, p.z);
    }
}

} // namespace

void draw_striped_drum(Vector3 bottom, float radius, float height, int stripes, Color first,
                       Color second)
{
    const int slices = stripes * 2;
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < slices; ++i)
    {
        const Color colour = (i / 2) % 2 == 0 ? first : second;
        rlColor4ub(colour.r, colour.g, colour.b, colour.a);
        const float a0 = 2.0f * PI * static_cast<float>(i) / slices;
        const float a1 = 2.0f * PI * static_cast<float>(i + 1) / slices;
        const Vector3 low0{bottom.x + radius * std::sin(a0), bottom.y,
                           bottom.z + radius * std::cos(a0)};
        const Vector3 low1{bottom.x + radius * std::sin(a1), bottom.y,
                           bottom.z + radius * std::cos(a1)};
        const Vector3 high0{low0.x, bottom.y + height, low0.z};
        const Vector3 high1{low1.x, bottom.y + height, low1.z};
        quad(low0, low1, high1, high0);
    }
    rlEnd();
}

void draw_banded_box(Vector3 bottom, Vector3 size, int bands, Color first, Color second)
{
    const float band = size.y / static_cast<float>(bands);
    for (int i = 0; i < bands; ++i)
    {
        const Color colour = i % 2 == 0 ? first : second;
        const Vector3 centre{bottom.x, bottom.y + band * (static_cast<float>(i) + 0.5f), bottom.z};
        DrawCube(centre, size.x, band, size.z, colour);
    }
}

void draw_star(Vector3 centre, float radius, Color colour)
{
    constexpr int points = 5;
    const float inner = radius * 0.45f;
    rlBegin(RL_TRIANGLES);
    rlColor4ub(colour.r, colour.g, colour.b, colour.a);
    for (int i = 0; i < points * 2; ++i)
    {
        const float r0 = i % 2 == 0 ? radius : inner;
        const float r1 = i % 2 == 0 ? inner : radius;
        const float a0 = PI * static_cast<float>(i) / points;
        const float a1 = PI * static_cast<float>(i + 1) / points;
        rlVertex3f(centre.x, centre.y, centre.z);
        rlVertex3f(centre.x + r1 * std::sin(a1), centre.y + r1 * std::cos(a1), centre.z);
        rlVertex3f(centre.x + r0 * std::sin(a0), centre.y + r0 * std::cos(a0), centre.z);
    }
    rlEnd();
}

void draw_cup(Props& props, Vector3 top, float depth)
{
    const auto& pictures = props.cup.textures();
    if (pictures.empty())
    {
        return;
    }
    draw_picture(pictures.front(), Vector3{top.x, top.y, top.z - depth * 0.35f}, cup_height,
                 cup_tint);
}

} // namespace ce::render
