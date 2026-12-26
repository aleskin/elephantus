#include "render/minigames/common/feather.hpp"

#include "render/minigames/common/stage.hpp"
#include "render/palette.hpp"
#include "render/soft_shapes.hpp"

#include <rlgl.h>

#include <cstddef>
#include <vector>

namespace ce::render
{

namespace
{

// Sizes in feather lengths; the whole feather with its hat is this many lengths tall.
constexpr float tall = 0.62f;
constexpr float vane_rx = 0.5f;
constexpr float vane_ry = 0.15f;
constexpr float vane_rz = 0.1f;
constexpr float head = -0.32f;
constexpr float hat_height = 0.3f;
// The shadow under the feather, in feather heights.
constexpr float shadow_half_width = 0.45f;
constexpr float shadow_half_depth = 0.3f;

constexpr Color vane_colour{250, 232, 140, 255};
constexpr Color quill_colour{255, 250, 225, 255};
constexpr Color band_colour{230, 190, 40, 255};
constexpr Color hat_colour{90, 50, 150, 255};
constexpr Color hat_band_colour{140, 90, 50, 255};
constexpr Color star_colour{250, 230, 120, 255};
constexpr Color eye_colour = palette::dark_text;
constexpr Color mouth_colour{200, 60, 80, 255};
constexpr Color stick_colour{140, 95, 55, 255};
constexpr Color straw_colour{220, 180, 90, 255};

// The side view with the witch in front, facing the heroes that come from the left.
constexpr std::size_t side_view = 2;

void ellipsoid(Vector3 centre, Vector3 radii, Color colour)
{
    rlPushMatrix();
    rlTranslatef(centre.x, centre.y, centre.z);
    rlScalef(radii.x, radii.y, radii.z);
    DrawSphereEx(Vector3{0.0f, 0.0f, 0.0f}, 1.0f, 8, 12, colour);
    rlPopMatrix();
}

} // namespace

void draw_magic_feather(SpriteSet& pictures, Vector3 bottom, float height)
{
    const std::vector<Texture2D>& views = pictures.textures();
    if (!views.empty())
    {
        const Texture2D& view = views.size() > side_view ? views[side_view] : views.front();
        const NoDepthWrites flat;
        draw_picture(view, bottom, height, WHITE);
        return;
    }
    const float l = height / tall;
    const float x = bottom.x;
    const float y = bottom.y + vane_ry * l;
    const float z = bottom.z;
    const float hx = x + head * l;
    const float top = y + vane_ry * l;

    ellipsoid(Vector3{x, y, z}, Vector3{vane_rx * l, vane_ry * l, vane_rz * l}, vane_colour);
    ellipsoid(Vector3{x + 0.42f * l, y - 0.04f * l, z}, Vector3{0.16f * l, 0.08f * l, 0.12f * l},
              vane_colour);
    DrawCylinderEx(Vector3{x + 0.68f * l, y, z}, Vector3{hx, y, z}, 0.012f * l, 0.012f * l, 6,
                   quill_colour);

    DrawCylinderEx(Vector3{hx - 0.06f * l, y, z}, Vector3{hx + 0.06f * l, y, z}, 0.158f * l,
                   0.158f * l, 12, band_colour);

    const float face_z = z + 0.095f * l;
    DrawSphere(Vector3{hx + 0.11f * l, y + 0.03f * l, face_z}, 0.022f * l, eye_colour);
    DrawSphere(Vector3{hx + 0.19f * l, y + 0.03f * l, face_z}, 0.022f * l, eye_colour);
    DrawCube(Vector3{hx + 0.15f * l, y - 0.05f * l, face_z}, 0.07f * l, 0.015f * l, 0.01f * l,
             mouth_colour);

    DrawCylinder(Vector3{hx, top, z}, 0.2f * l, 0.2f * l, 0.02f * l, 16, hat_colour);
    DrawCylinder(Vector3{hx, top + 0.02f * l, z}, 0.125f * l, 0.125f * l, 0.035f * l, 16,
                 hat_band_colour);
    DrawCylinderEx(Vector3{hx, top + 0.02f * l, z},
                   Vector3{hx - 0.07f * l, top + hat_height * l, z}, 0.12f * l, 0.0f, 16,
                   hat_colour);
    DrawSphere(Vector3{hx - 0.02f * l, top + 0.12f * l, z + 0.09f * l}, 0.016f * l, star_colour);
    DrawSphere(Vector3{hx - 0.05f * l, top + 0.2f * l, z + 0.05f * l}, 0.013f * l, star_colour);

    const float stick_y = bottom.y + 0.02f * l;
    const float stick_z = z + 0.12f * l;
    const float stick_end = x + 0.5f * l;
    DrawCylinderEx(Vector3{hx - 0.12f * l, stick_y, stick_z}, Vector3{stick_end, stick_y, stick_z},
                   0.014f * l, 0.014f * l, 6, stick_colour);
    DrawCylinderEx(Vector3{stick_end, stick_y, stick_z},
                   Vector3{stick_end + 0.2f * l, stick_y, stick_z}, 0.02f * l, 0.07f * l, 10,
                   straw_colour);
}

void draw_feather_on_line(SpriteSet& pictures, float x, float bottom, float height)
{
    draw_floor_shadow(x, height * shadow_half_width, height * shadow_half_depth);
    draw_magic_feather(pictures, Vector3{x, bottom, line_middle}, height);
}

} // namespace ce::render
