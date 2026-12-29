#include "render/minigames/circus/clown_view.hpp"

#include "render/minigames/circus/object_views.hpp"
#include "render/minigames/common/stage.hpp"
#include "render/soft_shapes.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>

namespace ce::render::circus
{

namespace
{

constexpr double visible_half_width = 16.0;
// Owner (2026-12-24): the clown is 4-5 times bigger than the elephant.
constexpr float standing_height = 4.6f;
// Owner (2026-12-26): lying, he is bigger and on the elephant's line; the top of his belly
// (04.png: the buttons, about half the picture height, at 0.41 of its width from his feet) is
// the podium the elephant lands on.
constexpr float lying_height = 2.6f;
constexpr float belly_from_left = 0.41f;
// A little behind the line: the thrown hoops land in front of him.
constexpr float behind_line = -0.6f;
constexpr float shadow_half_width = 1.3f;
constexpr float shadow_half_depth = 0.6f;
constexpr float walk_bob = 0.06f;
constexpr float walk_rate = 6.0f;
constexpr float limp_degrees = 7.0f;
constexpr float limp_rate = 4.0f;
constexpr float hop_height = 0.45f;
constexpr float hop_rate = 5.0f;
// The thrown hoop: from his hand, metres in front of him and up, over this much of the
// elephant's way.
constexpr float hand_front = 0.9f;
constexpr float hand_height = 3.2f;
constexpr float arc_height = 0.8f;
constexpr double flight_metres = 2.5;
constexpr double fall_down_time = 0.5;
// What the elephant ran into flies up and away, turning over.
constexpr float knock_time = 0.7f;
constexpr float knock_front = 5.0f;
constexpr float knock_up = 5.0f;
constexpr float knock_down = 8.0f;
constexpr float knock_turn = -400.0f;
constexpr Color stand_in_red{200, 40, 40, 255};
constexpr Color stand_in_white{240, 236, 228, 255};

enum Picture : std::size_t
{
    Whole = 0,
    Limping = 1,
    Hopping = 2,
    Lying = 3,
};

void draw_stand_in(float x, float lift, float height)
{
    constexpr int bands = 6;
    const float band = height / bands;
    for (int i = 0; i < bands; ++i)
    {
        const Vector3 middle{x, lift + band * (static_cast<float>(i) + 0.5f), behind_line};
        DrawCube(middle, height / 4.0f, band, 0.5f, i % 2 == 0 ? stand_in_red : stand_in_white);
    }
}

void draw_standing(const std::vector<Texture2D>& pictures, int legs, float x, double time)
{
    const float t = static_cast<float>(time);
    float lift = walk_bob * std::abs(std::sin(t * walk_rate));
    float tilt = 0.0f;
    Picture picture = Whole;
    if (legs == 1)
    {
        picture = Limping;
        tilt = limp_degrees * std::sin(t * limp_rate);
    }
    else if (legs >= 2)
    {
        picture = Hopping;
        lift = hop_height * std::abs(std::sin(t * hop_rate));
    }
    rlPushMatrix();
    rlTranslatef(x, 0.0f, behind_line);
    draw_floor_shadow(0.0f, shadow_half_width * (1.0f - lift / 2.0f), shadow_half_depth);
    rlRotatef(tilt, 0.0f, 0.0f, 1.0f);
    rlTranslatef(-x, 0.0f, -behind_line);
    if (pictures.size() <= picture)
    {
        draw_stand_in(x, lift, standing_height);
    }
    else
    {
        const NoDepthWrites flat;
        // The picture points right; he points at the elephant behind him.
        draw_picture(pictures[picture], Vector3{x, lift, behind_line}, standing_height, WHITE,
                     picture == Whole);
    }
    rlPopMatrix();
}

void draw_lying(const std::vector<Texture2D>& pictures, const core::circus::Podium& podium)
{
    const float x = static_cast<float>(podium.x);
    draw_floor_shadow(x, shadow_half_width * 1.6f, shadow_half_depth);
    if (pictures.size() <= Lying)
    {
        DrawCube(Vector3{x, static_cast<float>(podium.height) / 2.0f, line_middle},
                 static_cast<float>(podium.width), static_cast<float>(podium.height), 1.0f,
                 stand_in_red);
        return;
    }
    const Texture2D& picture = pictures[Lying];
    const float width = lying_height * static_cast<float>(picture.width) / picture.height;
    const float middle = x + (0.5f - belly_from_left) * width;
    const NoDepthWrites flat;
    draw_picture(picture, Vector3{middle, 0.0f, line_middle}, lying_height, WHITE);
}

} // namespace

void draw_clown(const core::circus::World& world, double elephant_x, Props& props, double time)
{
    const std::optional<core::circus::ClownFight>& fight = world.fight();
    if (!fight || !world.level().clown)
    {
        return;
    }
    const std::vector<Texture2D>& pictures = props.clown.textures();
    if (fight->down)
    {
        if (world.podium())
        {
            draw_lying(pictures, *world.podium());
        }
        return;
    }
    const double x = elephant_x + world.level().clown->ahead;
    draw_standing(pictures, fight->legs, static_cast<float>(x), time);
}

void draw_thrown_hoops(const core::circus::World& world, double elephant_x, Props& props,
                       double focus_x, std::optional<int> lane)
{
    const std::vector<core::circus::Hoop>& hoops = world.hoops();
    std::size_t seen = hoops.size();
    double reach = 0.0;
    double ahead = 0.0;
    if (const std::optional<core::circus::ClownFight>& fight = world.fight();
        fight && world.level().clown)
    {
        seen = std::min(seen, fight->first_throw + fight->thrown);
        reach = world.level().clown->reach;
        ahead = world.level().clown->ahead;
    }
    for (std::size_t i = 0; i < seen; ++i)
    {
        const core::circus::Hoop& hoop = hoops[i];
        if (hoop.lane != lane || std::abs(hoop.x - focus_x) > visible_half_width)
        {
            continue;
        }
        const double thrown_at = hoop.x - reach;
        // While the elephant is down the thing in the air comes down by itself.
        const double p = world.fight() && i >= world.fight()->on_floor
                             ? (elephant_x - thrown_at) / flight_metres +
                                   world.fight()->down_for / fall_down_time
                             : 1.0;
        if (p >= 1.0)
        {
            draw_hoop(hoop, props);
            continue;
        }
        // From the hand where he stood when he threw it, along an arc down to its place.
        const float k = static_cast<float>(std::clamp(p, 0.0, 1.0));
        const float from_x = static_cast<float>(ahead - reach) - hand_front;
        const float dx = from_x * (1.0f - k);
        const float dy = hand_height * (1.0f - k) +
                         arc_height * std::sin(k * std::numbers::pi_v<float>);
        rlPushMatrix();
        rlTranslatef(dx, dy, 0.0f);
        draw_hoop(hoop, props);
        rlPopMatrix();
    }
}

void draw_knocked(const core::circus::Knocked& knocked, Props& props)
{
    const float t = static_cast<float>(knocked.age);
    if (t >= knock_time)
    {
        return;
    }
    const float x = static_cast<float>(knocked.hoop.x);
    rlPushMatrix();
    rlTranslatef(x + knock_front * t, knock_up * t - knock_down * t * t, 0.0f);
    rlRotatef(knock_turn * t, 0.0f, 0.0f, 1.0f);
    rlTranslatef(-x, 0.0f, 0.0f);
    draw_hoop(knocked.hoop, props);
    rlPopMatrix();
}

} // namespace ce::render::circus
