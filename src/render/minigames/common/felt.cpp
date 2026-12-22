#include "render/minigames/common/felt.hpp"

#include "render/minigames/common/stage.hpp"
#include "render/soft_shapes.hpp"

#include <rlgl.h>

#include <algorithm>
#include <cmath>

namespace ce::render
{

namespace
{

constexpr float cup_height = 0.75f;
constexpr Color cup_tint{255, 255, 255, 255};
constexpr float drum_rim = 0.06f;
constexpr int drum_slices = 16;
constexpr int drum_stripes = 8;
constexpr Color drum_red{226, 50, 43, 255};
constexpr Color drum_white{251, 248, 240, 255};
constexpr Color drum_rim_colour{244, 210, 60, 255};
constexpr Color drum_star_colour{63, 167, 214, 255};
constexpr Color podium_red{226, 50, 43, 255};
constexpr Color podium_white{251, 248, 240, 255};
constexpr Color podium_top_colour{244, 210, 60, 255};
constexpr Color podium_star_colour{250, 214, 60, 255};
constexpr float podium_top = 0.06f;
// The drum's shadow is a little wider than the drum.
constexpr float shadow_spread = 1.25f;
// Just behind the hero standing on the podium.
constexpr float cup_z = -(path_front + 0.2f);

} // namespace

void draw_striped_drum(Vector3 bottom, float radius, float height, int stripes, Color first,
                       Color second)
{
    const int slices = stripes * 4;
    rlCheckRenderBatchLimit(slices * 6);
    const SoftLight light;
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < slices; ++i)
    {
        const Color colour = (i / 4) % 2 == 0 ? first : second;
        const float a0 = 2.0f * PI * static_cast<float>(i) / slices;
        const float a1 = 2.0f * PI * static_cast<float>(i + 1) / slices;
        const Vector3 n0{std::sin(a0), 0.0f, std::cos(a0)};
        const Vector3 n1{std::sin(a1), 0.0f, std::cos(a1)};
        const Vector3 low0{bottom.x + radius * n0.x, bottom.y, bottom.z + radius * n0.z};
        const Vector3 low1{bottom.x + radius * n1.x, bottom.y, bottom.z + radius * n1.z};
        const Vector3 high0{low0.x, bottom.y + height, low0.z};
        const Vector3 high1{low1.x, bottom.y + height, low1.z};
        light.vertex(low0, n0, colour);
        light.vertex(low1, n1, colour);
        light.vertex(high1, n1, colour);
        light.vertex(low0, n0, colour);
        light.vertex(high1, n1, colour);
        light.vertex(high0, n0, colour);
    }
    rlEnd();
}

void draw_circus_drum(Vector3 bottom, float radius, float height)
{
    if (height <= 2.0f * drum_rim)
    {
        return;
    }
    const float x = bottom.x;
    const float y = bottom.y;
    const float z = bottom.z;
    draw_striped_drum(bottom, radius, height, drum_stripes, drum_red, drum_white);
    const float rim = radius + 0.02f;
    soft_cylinder(bottom, Vector3{x, y + drum_rim, z}, rim, rim, drum_rim_colour, drum_slices);
    soft_cylinder(Vector3{x, y + height - drum_rim, z}, Vector3{x, y + height, z}, rim, rim,
                  drum_rim_colour, drum_slices);
    draw_star(Vector3{x, y + height / 2.0f, z + radius + 0.01f}, height * 0.25f,
              drum_star_colour);
}

void draw_banded_box(Vector3 bottom, Vector3 size, int bands, Color first, Color second)
{
    const float band = size.y / static_cast<float>(bands);
    for (int i = 0; i < bands; ++i)
    {
        const Color colour = i % 2 == 0 ? first : second;
        const Vector3 centre{bottom.x, bottom.y + band * (static_cast<float>(i) + 0.5f), bottom.z};
        soft_cube(centre, Vector3{size.x, band, size.z}, colour);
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

void draw_drum_on_path(float x, float radius, float height)
{
    draw_floor_shadow(x, radius * shadow_spread, radius * shadow_spread);
    const NoDepthWrites flat;
    draw_circus_drum(Vector3{x, 0.0f, line_middle}, radius, height);
}

void draw_circus_podium(Props& props, float x, Vector3 size, int bands)
{
    const float h = size.y;
    const float z = behind_path_front(size.z);
    draw_banded_box(Vector3{x, 0.0f, z}, Vector3{size.x, h - podium_top, size.z}, bands,
                    podium_red, podium_white);
    soft_cube(Vector3{x, h - podium_top / 2.0f, z},
              Vector3{size.x + 0.1f, podium_top, size.z + 0.1f}, podium_top_colour);
    draw_star(Vector3{x, h / 2.0f, path_front + 0.01f}, std::min(size.x, h) * 0.3f,
              podium_star_colour);
    const auto& pictures = props.cup.textures();
    if (!pictures.empty())
    {
        draw_picture(pictures.front(), Vector3{x, h, cup_z}, cup_height, cup_tint);
    }
}

} // namespace ce::render
