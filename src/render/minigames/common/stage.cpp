#include "render/minigames/common/stage.hpp"

#include <raylib.h>
#include <rlgl.h>

namespace ce::render
{

namespace
{

constexpr float marker_step = 5.0f;
constexpr float marker_z = 1.0f;
constexpr Color marker_colour{214, 160, 92, 255};
constexpr float finish_line_length = 4.0f;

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

void draw_distance_marks(float length, bool finish_line)
{
    for (float x = 0.0f; x <= length + 0.01f; x += marker_step)
    {
        DrawCube(Vector3{x, 0.005f, marker_z}, 0.06f, 0.01f, 0.6f, marker_colour);
    }
    if (finish_line)
    {
        DrawCube(Vector3{length, 0.01f, 0.0f}, 0.15f, 0.02f, finish_line_length, WHITE);
    }
}

} // namespace ce::render
