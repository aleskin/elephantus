#include "render/minigames/circus/elephant_view.hpp"

#include <raylib.h>
#include <rlgl.h>

namespace ce::render::circus
{

namespace
{

constexpr float body_depth = 1.0f;
constexpr Color body_color = LIGHTGRAY;
constexpr Color edge_color = DARKGRAY;
constexpr Color fallen_color{200, 120, 120, 255};

// TODO(CEL-00018): grey blocks until the elephant gets a shape; one block per state so
// the state is visible in the screenshots.
constexpr float upright_width = 0.9f;
constexpr float upright_height = 1.7f;
constexpr float head_size = 0.5f;
constexpr float ball_size = 0.9f;

void block(Vector3 centre, float width, float height, Color color)
{
    DrawCube(centre, width, height, body_depth, color);
    DrawCubeWires(centre, width, height, body_depth, edge_color);
}

void draw_upright(float x, float y)
{
    block(Vector3{x, y + upright_height / 2.0f, 0.0f}, upright_width, upright_height, body_color);
    // A small block in front marks where the elephant looks.
    block(Vector3{x + upright_width / 2.0f, y + upright_height - head_size / 2.0f, 0.0f}, head_size,
          head_size, body_color);
}

float salto_angle(const core::circus::Elephant& elephant)
{
    // Forward: clockwise seen from the camera while going +x; backward: the other way.
    const float turn = elephant.backward ? 360.0f : -360.0f;
    return turn * static_cast<float>(elephant.salto);
}

void draw_salto(const core::circus::Elephant& elephant)
{
    const float x = static_cast<float>(elephant.x);
    const float cy = static_cast<float>(elephant.centre_y());
    const float angle = salto_angle(elephant);

    rlPushMatrix();
    rlTranslatef(x, cy, 0.0f);
    rlRotatef(angle, 0.0f, 0.0f, 1.0f);
    block(Vector3{0.0f, 0.0f, 0.0f}, ball_size, ball_size, body_color);
    block(Vector3{ball_size / 2.0f, ball_size / 2.0f - head_size / 2.0f, 0.0f}, head_size / 2.0f,
          head_size, body_color);
    rlPopMatrix();
}

// TODO(CEL-00067-06): how the model walks on two legs comes with the real model; for now it
// leans back on its hind legs.
constexpr float walk_lean = 30.0f;

void draw_with_model(const core::circus::Elephant& elephant, const GameModel& model)
{
    const float x = static_cast<float>(elephant.x);
    const float y = static_cast<float>(elephant.y);
    const float half = static_cast<float>(core::circus::Elephant::length) / 2.0f;
    const Vector3 feet{x, y, 0.0f};
    switch (elephant.state)
    {
    case core::circus::ElephantState::Standing:
        draw_model(model, feet, feet, 0.0f, WHITE);
        break;
    case core::circus::ElephantState::Walking:
        draw_model(model, feet, Vector3{x - half, y, 0.0f}, walk_lean, WHITE);
        break;
    case core::circus::ElephantState::Jumping:
        draw_model(model, feet, Vector3{x, static_cast<float>(elephant.centre_y()), 0.0f},
                   salto_angle(elephant), WHITE);
        break;
    case core::circus::ElephantState::Fallen:
        draw_model(model, Vector3{x, 0.0f, 0.0f}, Vector3{x, 0.0f, 0.0f}, 0.0f, fallen_color);
        break;
    }
}

} // namespace

void draw_elephant(const core::circus::Elephant& elephant, const GameModel* model)
{
    if (model != nullptr)
    {
        draw_with_model(elephant, *model);
        return;
    }
    const float x = static_cast<float>(elephant.x);
    const float length = static_cast<float>(core::circus::Elephant::length);
    const float height = static_cast<float>(core::circus::Elephant::height);

    switch (elephant.state)
    {
    case core::circus::ElephantState::Standing:
        block(Vector3{x, height / 2.0f, 0.0f}, length, height, body_color);
        break;
    case core::circus::ElephantState::Walking:
        draw_upright(x, static_cast<float>(elephant.y));
        break;
    case core::circus::ElephantState::Jumping:
        draw_salto(elephant);
        break;
    case core::circus::ElephantState::Fallen:
        block(Vector3{x, height / 4.0f, 0.0f}, length, height / 2.0f, fallen_color);
        break;
    }
}

} // namespace ce::render::circus
