#pragma once

#include <raylib.h>

namespace ce::render
{

// How far the camera stands from the stage line and how high (CEL-00127). The default is the
// elephant's shot; a mini-game with small heroes comes closer.
struct CameraShot
{
    float distance = 9.5f;
    float eye_height = 2.5f;
    float look_height = 1.2f;
    float field_of_view = 45.0f;
};

// Perspective camera from the side of the path, looking at focus_x. One for all mini-games.
Camera3D side_camera(float focus_x, const CameraShot& shot = {});

} // namespace ce::render
