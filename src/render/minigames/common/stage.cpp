#include "render/minigames/common/stage.hpp"

#include "render/soft_shapes.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <cmath>

namespace ce::render
{

namespace
{

constexpr float marker_step = 5.0f;
// Owner (2026-12-22, CEL-00136): the marks run across the line, the hero walks along their middle.
constexpr float marker_length = 2.0f;
constexpr Color marker_colour{214, 160, 92, 255};
constexpr float finish_line_length = 4.0f;

// Just above the sand and the distance marks; darker in the middle, soft at the edge.
constexpr float shadow_y = 0.012f;
constexpr Color shadow_colour{90, 50, 30, 55};
constexpr int shadow_layers = 3;
constexpr float box_shadow_edge = 0.3f;
constexpr Color box_shadow_colour{90, 50, 30, 75};
constexpr int shadow_slices = 24;

void flat_ellipse(float x, float y, float rx, float rz, Color colour)
{
    rlBegin(RL_TRIANGLES);
    rlColor4ub(colour.r, colour.g, colour.b, colour.a);
    for (int i = 0; i < shadow_slices; ++i)
    {
        const float a0 = 2.0f * PI * static_cast<float>(i) / shadow_slices;
        const float a1 = 2.0f * PI * static_cast<float>(i + 1) / shadow_slices;
        rlVertex3f(x, y, line_middle);
        rlVertex3f(x + rx * std::cos(a0), y, line_middle - rz * std::sin(a0));
        rlVertex3f(x + rx * std::cos(a1), y, line_middle - rz * std::sin(a1));
    }
    rlEnd();
}

} // namespace

OnStageLine::OnStageLine(const StageLine& line)
{
    rlPushMatrix();
    rlTranslatef(0.0f, 0.0f, line.z);
}

OnStageLine::~OnStageLine()
{
    rlPopMatrix();
}

void draw_box_shadow(float x, float z, float half_width, float half_depth)
{
    const NoDepthWrites flat;
    for (int i = 0; i < shadow_layers; ++i)
    {
        const float around =
            box_shadow_edge * static_cast<float>(shadow_layers - i) / shadow_layers;
        DrawPlane(Vector3{x, shadow_y + 0.001f * static_cast<float>(i), z},
                  Vector2{2.0f * (half_width + around), 2.0f * (half_depth + around)},
                  box_shadow_colour);
    }
}

void draw_floor_shadow(float x, float half_width, float half_depth)
{
    if (half_width <= 0.0f || half_depth <= 0.0f)
    {
        return;
    }
    const NoDepthWrites flat;
    for (int i = 0; i < shadow_layers; ++i)
    {
        const float k = 1.0f - 0.25f * static_cast<float>(i);
        flat_ellipse(x, shadow_y + 0.001f * static_cast<float>(i), half_width * k,
                     half_depth * k, shadow_colour);
    }
}

void draw_distance_marks(float length, bool finish_line)
{
    const NoDepthWrites flat;
    for (float x = 0.0f; x <= length + 0.01f; x += marker_step)
    {
        DrawCube(Vector3{x, 0.005f, line_middle}, 0.06f, 0.01f, marker_length, marker_colour);
    }
    if (finish_line)
    {
        DrawCube(Vector3{length, 0.01f, 0.0f}, 0.15f, 0.02f, finish_line_length, WHITE);
    }
}

} // namespace ce::render
