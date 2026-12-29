#include "render/minigames/common/felt.hpp"

#include "render/minigames/common/stage.hpp"
#include "render/palette.hpp"
#include "render/soft_shapes.hpp"

#include <rlgl.h>

#include <algorithm>
#include <cmath>

namespace ce::render
{

namespace
{

// The warm yellow of the drum's rims (art/drum/out).
constexpr Color felt_gold{246, 190, 62, 255};
constexpr float cup_height = 0.75f;
constexpr Color cup_tint{255, 255, 255, 255};
constexpr float drum_rim = 0.06f;
constexpr int drum_slices = 16;
constexpr int drum_stripes = 8;
constexpr Color drum_red = palette::red;
constexpr Color drum_white = palette::white;
constexpr Color drum_rim_colour = palette::yellow;
constexpr Color drum_star_colour = palette::blue;
constexpr Color podium_red = palette::red;
constexpr Color podium_white = palette::white;
constexpr Color podium_top_colour = felt_gold;
constexpr Color podium_star_colour = palette::star;
constexpr float podium_top = 0.1f;
constexpr float podium_top_bulge = 0.05f;
constexpr float band_bulge = 0.03f;
constexpr float seam_below = 0.025f;
constexpr Color white_thread{250, 246, 236, 255};
constexpr Color red_thread{190, 40, 40, 255};
// The drum's shadow is a little wider than the drum.
constexpr float shadow_spread = 1.25f;
// The circus barrier (CEL-00135).
constexpr Color barrier_red = palette::red;
constexpr Color barrier_white = palette::white;
constexpr Color barrier_gold = felt_gold;
constexpr float post_band = 0.2f;
constexpr float post_ball = 1.8f; // in post radii
constexpr float bar_band = 0.15f;
constexpr float bar_cap = 0.03f;
constexpr float curtain_stripe = 0.14f;
constexpr float curtain_hem = 0.07f;
constexpr float pompon_radius = 0.035f;
// Just behind the hero standing on the podium.
constexpr float cup_z = -(path_front + 0.2f);
constexpr float cup_in_hands = 0.4f;
constexpr float cup_before_hero = 0.1f;
constexpr float cup_arc = 2.2f;

Color colour_of_thread(Color cloth)
{
    return cloth.g > 150 ? red_thread : white_thread;
}

} // namespace

void draw_striped_drum(Vector3 bottom, float radius, float height, int stripes, Color first,
                       Color second)
{
    const int slices = stripes * 4;
    const SoftLight light;
    const SoftTriangles triangles(slices * 6);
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
        const Vector2 c0{a0 * radius, 0.0f};
        const Vector2 c1{a1 * radius, height};
        light.vertex(low0, n0, colour, c0);
        light.vertex(low1, n1, colour, Vector2{c1.x, c0.y});
        light.vertex(high1, n1, colour, c1);
        light.vertex(low0, n0, colour, c0);
        light.vertex(high1, n1, colour, c1);
        light.vertex(high0, n0, colour, Vector2{c0.x, c1.y});
    }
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
        soft_cushion(centre, Vector3{size.x, band, size.z}, band_bulge, colour);
        if (i + 1 < bands)
        {
            const float y = centre.y + band / 2.0f - seam_below;
            const float front = bottom.z + size.z / 2.0f + band_bulge * 0.55f;
            const float right = bottom.x + size.x / 2.0f + band_bulge * 0.55f;
            soft_stitches(Vector3{bottom.x - size.x / 2.0f, y, front}, Vector3{right, y, front},
                          Vector3{0.0f, 0.0f, 1.0f}, colour_of_thread(colour));
            soft_stitches(Vector3{right, y, front}, Vector3{right, y, front - size.z},
                          Vector3{1.0f, 0.0f, 0.0f}, colour_of_thread(colour));
        }
    }
}

void draw_star(Vector3 centre, float radius, Color colour)
{
    constexpr int points = 5;
    const float inner = radius * 0.45f;
    // Stuffed: the middle stands out, the points lean back.
    const float stuffing = radius * 0.22f;
    const SoftLight light;
    const SoftTriangles triangles(points * 6);
    for (int i = 0; i < points * 2; ++i)
    {
        const float r0 = i % 2 == 0 ? radius : inner;
        const float r1 = i % 2 == 0 ? inner : radius;
        const float a0 = PI * static_cast<float>(i) / points;
        const float a1 = PI * static_cast<float>(i + 1) / points;
        const auto put = [&](float r, float a)
        {
            const Vector2 flat{r * std::sin(a), r * std::cos(a)};
            const Vector3 normal{0.6f * std::sin(a) * r / radius, 0.6f * std::cos(a) * r / radius,
                                 0.8f};
            light.vertex(Vector3{centre.x + flat.x, centre.y + flat.y,
                                 centre.z + stuffing * (1.0f - r / radius)},
                         normal, colour, flat);
        };
        put(0.0f, 0.0f);
        put(r1, a1);
        put(r0, a0);
    }
}

void draw_drum_on_path(Props& props, float x, float radius, float height)
{
    draw_floor_shadow(x, radius * shadow_spread, radius * shadow_spread);
    const NoDepthWrites flat;
    const std::vector<Texture2D>& pictures = props.drum.textures();
    if (!pictures.empty())
    {
        const Texture2D& drum = pictures.front();
        const float width =
            height * static_cast<float>(drum.width) / static_cast<float>(drum.height);
        rlPushMatrix();
        rlTranslatef(x, 0.0f, line_middle);
        rlScalef(2.0f * radius / width, 1.0f, 1.0f);
        draw_picture(drum, Vector3{}, height, WHITE);
        rlPopMatrix();
        return;
    }
    draw_circus_drum(Vector3{x, 0.0f, line_middle}, radius, height);
}

void draw_striped_post(Vector3 foot, float height, float radius)
{
    const int bands = std::max(1, static_cast<int>(std::round(height / post_band)));
    const float band = height / static_cast<float>(bands);
    for (int i = 0; i < bands; ++i)
    {
        const float y = foot.y + band * static_cast<float>(i);
        soft_cylinder(Vector3{foot.x, y, foot.z}, Vector3{foot.x, y + band, foot.z}, radius,
                      radius, i % 2 == 0 ? barrier_red : barrier_white, 10);
    }
    soft_sphere(Vector3{foot.x, foot.y + height, foot.z}, radius * post_ball, barrier_gold, 10);
}

void draw_striped_bar(Vector3 centre, float length, float radius)
{
    const float inner = length - 2.0f * bar_cap;
    const int bands = std::max(1, static_cast<int>(std::round(inner / bar_band)) | 1);
    const float band = inner / static_cast<float>(bands);
    const float back = centre.z - length / 2.0f;
    for (int i = 0; i < bands; ++i)
    {
        const float z = back + bar_cap + band * static_cast<float>(i);
        soft_cylinder(Vector3{centre.x, centre.y, z}, Vector3{centre.x, centre.y, z + band},
                      radius, radius, i % 2 == 0 ? barrier_red : barrier_white);
    }
    // One long seam along the side seen from the camera.
    soft_stitches(
        Vector3{centre.x + radius * 0.7f, centre.y + radius * 0.72f, back + bar_cap},
        Vector3{centre.x + radius * 0.7f, centre.y + radius * 0.72f, back + bar_cap + inner},
        Vector3{0.7f, 0.7f, 0.0f}, white_thread);
    for (const float z : {back, centre.z + length / 2.0f - bar_cap})
    {
        soft_cylinder(Vector3{centre.x, centre.y, z}, Vector3{centre.x, centre.y, z + bar_cap},
                      radius * 1.15f, radius * 1.15f, barrier_gold);
    }
}

void draw_striped_curtain(float x, float bottom, float top, float width, float depth)
{
    // Stripes both along x and along z, so the front and the side both show red and white.
    const int across = std::max(2, static_cast<int>(std::round(width / curtain_stripe)));
    const int along = std::max(2, static_cast<int>(std::round(depth / curtain_stripe)));
    const float stripe_x = width / static_cast<float>(across);
    const float stripe_z = depth / static_cast<float>(along);
    const float left = x - width / 2.0f;
    const float back = -depth / 2.0f;
    const float cloth_bottom = bottom + curtain_hem;
    for (int i = 0; i < across; ++i)
    {
        for (int j = 0; j < along; ++j)
        {
            if (i != 0 && i != across - 1 && j != 0 && j != along - 1)
            {
                continue;
            }
            const Vector3 centre{left + stripe_x * (static_cast<float>(i) + 0.5f),
                                 (cloth_bottom + top) / 2.0f,
                                 back + stripe_z * (static_cast<float>(j) + 0.5f)};
            soft_cube(centre, Vector3{stripe_x, top - cloth_bottom, stripe_z},
                      (i + j) % 2 == 0 ? barrier_red : barrier_white);
        }
    }
    soft_cube(Vector3{x, bottom + curtain_hem / 2.0f, 0.0f},
              Vector3{width + 0.02f, curtain_hem, depth + 0.02f}, barrier_gold);
    soft_stitches(Vector3{left, bottom + curtain_hem * 0.75f, depth / 2.0f + 0.01f},
                  Vector3{left + width, bottom + curtain_hem * 0.75f, depth / 2.0f + 0.01f},
                  Vector3{0.0f, 0.0f, 1.0f}, white_thread);
    // Pompons along the front of the hem, one under every stripe.
    const float front = depth / 2.0f + 0.01f;
    for (int i = 0; i < across; ++i)
    {
        const float cx = left + stripe_x * (static_cast<float>(i) + 0.5f);
        soft_sphere(Vector3{cx, bottom + curtain_hem / 2.0f, front}, pompon_radius,
                    (i + along - 1) % 2 == 0 ? barrier_white : barrier_red, 8);
    }
}

void draw_circus_podium(Props& props, float x, Vector3 size, int bands, bool with_cup)
{
    const float h = size.y;
    const float z = behind_path_front(size.z);
    draw_box_shadow(x, z, size.x / 2.0f, size.z / 2.0f);
    draw_banded_box(Vector3{x, 0.0f, z}, Vector3{size.x, h - podium_top, size.z}, bands,
                    podium_red, podium_white);
    const Vector3 lid{size.x + 0.04f, podium_top, size.z + 0.04f};
    soft_cushion(Vector3{x, h - podium_top / 2.0f, z}, lid, podium_top_bulge, podium_top_colour);
    const float seam_y = h - podium_top * 0.62f;
    const float seam_z = z + lid.z / 2.0f + podium_top_bulge;
    soft_stitches(Vector3{x - lid.x / 2.0f, seam_y, seam_z},
                  Vector3{x + lid.x / 2.0f, seam_y, seam_z}, Vector3{0.0f, 0.0f, 1.0f},
                  white_thread);
    draw_star(Vector3{x, (h - podium_top) / 2.0f, path_front + band_bulge + 0.01f},
              std::min(size.x, h) * 0.34f, podium_star_colour);
    const auto& pictures = props.cup.textures();
    if (with_cup && !pictures.empty())
    {
        draw_picture(pictures.front(), Vector3{x, h, cup_z}, cup_height, cup_tint);
    }
}

bool record_cup_behind(float taken)
{
    return taken < 0.5f;
}

void draw_record_cup(Props& props, float podium_x, Vector3 feet, float taken)
{
    const auto& gold = props.record_cups.textures();
    const auto& pictures = gold.empty() ? props.cup.textures() : gold;
    if (pictures.empty())
    {
        return;
    }
    // Out from behind the hero in an arc over his head, then down into the hands.
    const float over = std::sin(taken * PI) * cup_arc;
    const Vector3 from{podium_x, feet.y, cup_z};
    const Vector3 cup{from.x + (feet.x - from.x) * taken, feet.y + cup_in_hands * taken + over,
                      record_cup_behind(taken) ? from.z : feet.z + cup_before_hero};
    draw_picture(pictures.front(), cup, cup_height, cup_tint);
}

} // namespace ce::render
