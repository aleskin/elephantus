#include "render/minigames/snake/pair_view.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace ce::render::snake
{

namespace
{

using core::snake::Pair;
using core::snake::PairState;
using core::snake::Pose;
using core::snake::Span;
using core::snake::Who;

// TODO(CEL-00067): the colours and shapes wait for Polina's drawings.
constexpr Color snake_colour{110, 170, 90, 255};
constexpr Color snake_belly{170, 210, 120, 255};
constexpr Color parrot_colour{220, 70, 60, 255};
constexpr Color wing_colour{60, 120, 210, 255};
constexpr Color beak_colour{250, 204, 80, 255};
constexpr Color perch_colour{140, 95, 55, 255};
constexpr Color eye_colour{20, 20, 20, 255};
constexpr Color tear_colour{120, 190, 255, 255};
constexpr Color edge_colour{40, 40, 40, 255};

constexpr float snake_depth = 0.35f;
constexpr int segment_count = 5;
constexpr float body_height = 0.2f;
constexpr float flat_height = 0.14f;
constexpr float head_size = 0.26f;
constexpr float hump_speed = 1.5f; // humps a second while crawling

constexpr float parrot_body = 0.32f;
constexpr float parrot_head = 0.22f;
constexpr float parrot_depth = 0.3f;

void part(Vector3 centre, Vector3 size, Color colour)
{
    DrawCube(centre, size.x, size.y, size.z, colour);
    DrawCubeWires(centre, size.x, size.y, size.z, edge_colour);
}

Color sad(Color colour)
{
    return Color{static_cast<unsigned char>(colour.r * 0.6f + 60),
                 static_cast<unsigned char>(colour.g * 0.6f + 60),
                 static_cast<unsigned char>(colour.b * 0.6f + 90), 255};
}

bool is_sad(const Pair& pair, Who who)
{
    return pair.state == PairState::Hit && (pair.hit == who || pair.hit == Who::Both);
}

// A tear drops from the eye again and again.
void draw_tear(Vector3 eye, double seconds)
{
    const float fall = static_cast<float>(std::fmod(seconds, 0.8) / 0.8);
    part(Vector3{eye.x, eye.y - 0.05f - fall * 0.3f, eye.z + 0.02f}, Vector3{0.05f, 0.08f, 0.05f},
         tear_colour);
}

void draw_snake_head(Vector3 centre, Color colour, bool sad_face, double seconds)
{
    part(centre, Vector3{head_size, head_size, snake_depth}, colour);
    const Vector3 eye{centre.x + head_size * 0.2f, centre.y + head_size * 0.15f,
                      snake_depth / 2.0f + 0.01f};
    part(eye, Vector3{0.06f, sad_face ? 0.03f : 0.06f, 0.02f}, eye_colour);
    if (sad_face)
    {
        draw_tear(eye, seconds);
    }
}

// Coiled up into a little pyramid (owner, 2026-12-02); `k` 0..1 - how far it stretched out.
void draw_coil(float x, float k, Color colour)
{
    constexpr std::array<float, 3> rings = {0.7f, 0.5f, 0.3f};
    const float length = static_cast<float>(Pair::snake_length);
    float y = 0.0f;
    for (std::size_t i = 0; i < rings.size(); ++i)
    {
        const float width = rings[i] + (length - rings[i]) * k;
        const float height = 0.16f * (1.0f - k) + body_height * k / rings.size();
        part(Vector3{x, y + height / 2.0f, 0.0f}, Vector3{width, height, snake_depth},
             i % 2 == 0 ? colour : snake_belly);
        y += height;
    }
    draw_snake_head(Vector3{x + (length / 2.0f) * k, y + head_size / 2.0f, 0.0f}, colour, false,
                    0.0);
}

void draw_snake(const Pair& pair, double time)
{
    const bool sad_face = is_sad(pair, Who::Snake);
    const Color colour = sad_face ? sad(snake_colour) : snake_colour;
    const float x = static_cast<float>(pair.x);
    const float y = static_cast<float>(pair.y);
    const float length = static_cast<float>(Pair::snake_length);
    const Span span = core::snake::snake_span(pair);
    const bool flat = span.top - span.bottom < 0.25;
    const float height = flat ? flat_height : body_height;
    const float segment = length / segment_count;

    // The hump runs along the body while the pair crawls; pressed down it is gone.
    const float phase = static_cast<float>(std::fmod(time * hump_speed, 1.0));
    const int hump = pair.moving ? static_cast<int>(phase * (segment_count - 1)) : 2;
    for (int i = 0; i < segment_count; ++i)
    {
        const float sx = x - length / 2.0f + segment * (i + 0.5f);
        // The hump: the segment arches up, its neighbours half as much.
        float lift = 0.0f;
        if (!flat && pair.pose != Pose::FlyTogether)
        {
            const int from_hump = std::abs(i - hump);
            const float top = static_cast<float>(span.top - span.bottom) - height;
            lift = from_hump == 0 ? top : (from_hump == 1 ? top / 2.0f : 0.0f);
        }
        part(Vector3{sx, y + lift + height / 2.0f, 0.0f}, Vector3{segment, height, snake_depth},
             i % 2 == 0 ? colour : snake_belly);
    }
    // Sad: the head lies on the floor.
    const float head_y = sad_face ? head_size / 2.0f : y + std::max(height, head_size) / 2.0f;
    draw_snake_head(Vector3{x + length / 2.0f + head_size / 2.0f, head_y, 0.0f}, colour, sad_face,
                    pair.state_time);
}

// The parrot standing with its feet at `feet`. `wings` 0 - folded, 1 - wide open; `flap`
// moves them up and down; `tilt` - degrees, forward is negative.
void draw_parrot_at(Vector3 feet, float wings, float flap, float tilt, bool sad_face,
                    double seconds)
{
    const Color body = sad_face ? sad(parrot_colour) : parrot_colour;
    const Color wing = sad_face ? sad(wing_colour) : wing_colour;
    rlPushMatrix();
    rlTranslatef(feet.x, feet.y, feet.z);
    rlRotatef(tilt, 0.0f, 0.0f, 1.0f);
    part(Vector3{0.0f, parrot_body / 2.0f + 0.04f, 0.0f},
         Vector3{parrot_body * 0.8f, parrot_body, parrot_depth}, body);
    const Vector3 head{parrot_body * 0.25f, parrot_body + parrot_head / 2.0f + 0.02f, 0.0f};
    part(head, Vector3{parrot_head, parrot_head, parrot_depth * 0.9f}, body);
    part(Vector3{head.x + parrot_head / 2.0f + 0.05f, head.y - 0.02f, 0.0f},
         Vector3{0.1f, 0.07f, 0.08f}, beak_colour);
    part(Vector3{-parrot_body * 0.5f, parrot_body * 0.3f, 0.0f}, Vector3{0.18f, 0.06f, 0.12f},
         wing);
    const Vector3 eye{head.x + 0.04f, head.y + 0.03f, parrot_depth * 0.45f + 0.01f};
    part(eye, Vector3{0.05f, sad_face ? 0.025f : 0.05f, 0.02f}, eye_colour);
    if (sad_face)
    {
        draw_tear(eye, seconds);
    }
    // The wings on both sides: folded along the body or raised up above the back.
    const float raise = wings * (0.28f + 0.1f * flap / 25.0f);
    for (const float side : {1.0f, -1.0f})
    {
        part(Vector3{-0.04f * wings, parrot_body * 0.55f + raise,
                     side * (parrot_depth / 2.0f + 0.03f)},
             Vector3{0.24f + 0.08f * wings, 0.24f + 0.1f * wings, 0.04f}, wing);
    }
    part(Vector3{-0.02f, 0.02f, 0.0f}, Vector3{0.04f, 0.04f, 0.16f}, beak_colour);
    rlPopMatrix();
}

float flap_of(double time, double speed)
{
    return 25.0f * static_cast<float>(std::sin(time * speed * 2.0 * PI));
}

void draw_parrot(const Pair& pair, double time)
{
    const Span span = core::snake::parrot_span(pair);
    const float x = static_cast<float>(pair.x) - 0.1f;
    const Vector3 feet{x, static_cast<float>(span.bottom), 0.0f};
    const bool sad_face = is_sad(pair, Who::Parrot);
    if (pair.fell_off && sad_face)
    {
        // Let go of A: the parrot slides off the snake's back and lies on the floor.
        constexpr double fall_time = 0.3;
        const float k = static_cast<float>(std::min(pair.state_time / fall_time, 1.0));
        const Vector3 lying{x - 0.35f * k, feet.y + (0.13f - feet.y) * k, 0.4f * k};
        draw_parrot_at(lying, 0.4f * k, 0.0f, 90.0f * k, true, pair.state_time);
        return;
    }
    if (sad_face)
    {
        // Sad: slumped forward, wings hanging. TODO(CEL-00092): Polina says how it grieves.
        draw_parrot_at(feet, 0.0f, 0.0f, -35.0f, true, pair.state_time);
        return;
    }
    switch (pair.pose)
    {
    case Pose::WingsOpen:
        draw_parrot_at(feet, 1.0f, flap_of(time, 3.0), 0.0f, false, 0.0);
        return;
    case Pose::FlyTogether:
    case Pose::ParrotUp:
        draw_parrot_at(feet, 1.0f, flap_of(time, 5.0), 0.0f, false, 0.0);
        return;
    case Pose::Ducked:
    case Pose::Pressed:
        draw_parrot_at(feet, 0.0f, 0.0f, -15.0f, false, 0.0);
        return;
    case Pose::Hop:
        draw_parrot_at(feet, 0.3f, 0.0f, 0.0f, false, 0.0);
        return;
    case Pose::Normal:
        break;
    }
    if (pair.state == PairState::Greeting)
    {
        // Up on the pedestal: waves its wings to the audience.
        draw_parrot_at(feet, 1.0f, flap_of(pair.state_time, 1.5), 0.0f, false, 0.0);
        return;
    }
    draw_parrot_at(feet, 0.0f, 0.0f, 0.0f, false, 0.0);
}

void draw_perch(float x)
{
    part(Vector3{x, perch_height / 2.0f, -0.2f}, Vector3{0.08f, perch_height, 0.08f}, perch_colour);
    part(Vector3{x, perch_height, -0.2f}, Vector3{0.5f, 0.06f, 0.06f}, perch_colour);
    part(Vector3{x, 0.03f, -0.2f}, Vector3{0.4f, 0.06f, 0.4f}, perch_colour);
}

} // namespace

Pair blend(const Pair& previous, const Pair& current, double alpha)
{
    Pair shown = current;
    if (previous.state != current.state)
    {
        return shown;
    }
    shown.x = previous.x + (current.x - previous.x) * alpha;
    shown.y = previous.y + (current.y - previous.y) * alpha;
    shown.parrot_lift = previous.parrot_lift + (current.parrot_lift - previous.parrot_lift) * alpha;
    return shown;
}

void draw_pair(const Pair& pair, double start_x, double time, double join_time)
{
    const float perch_x = static_cast<float>(start_x - perch_offset);
    draw_perch(perch_x);
    const float x = static_cast<float>(pair.x);
    if (pair.state == PairState::Apart || pair.state == PairState::Joining)
    {
        const float k = pair.state == PairState::Apart
                            ? 0.0f
                            : static_cast<float>(std::clamp(pair.state_time / join_time, 0.0, 1.0));
        draw_coil(x, k, snake_colour);
        // The parrot flies from the perch down onto the snake's back.
        const Vector3 from{perch_x, perch_height + 0.03f, -0.2f};
        const Vector3 to{x - 0.1f, 0.45f, 0.0f};
        const float hop = 0.5f * std::sin(PI * k);
        const Vector3 feet{from.x + (to.x - from.x) * k, from.y + (to.y - from.y) * k + hop,
                           from.z + (to.z - from.z) * k};
        draw_parrot_at(feet, k > 0.0f && k < 1.0f ? 1.0f : 0.0f, flap_of(time, 5.0), 0.0f, false,
                       0.0);
        return;
    }
    draw_snake(pair, time);
    draw_parrot(pair, time);
}

} // namespace ce::render::snake
