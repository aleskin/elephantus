#include "render/camera.hpp"

namespace ce::render
{

Camera3D side_camera(float focus_x, const CameraShot& shot)
{
    Camera3D camera{};
    camera.position = Vector3{focus_x, shot.eye_height, shot.distance};
    camera.target = Vector3{focus_x, shot.look_height, 0.0f};
    camera.up = Vector3{0.0f, 1.0f, 0.0f};
    camera.fovy = shot.field_of_view;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}

} // namespace ce::render
