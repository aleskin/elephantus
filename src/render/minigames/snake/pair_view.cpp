#include "render/minigames/snake/pair_view.hpp"

#include "render/palette.hpp"
#include "render/soft_shapes.hpp"
#include "render/sprites.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ce::render::snake
{

namespace
{

using core::snake::Pair;
using core::snake::PairState;
using core::snake::Pose;
using core::snake::Span;
using core::snake::Who;

// Soft felt toys after the trial AI pictures (art/snake, art/parrot candidates, CEL-00114) in
// Polina's palette (art/style.md). TODO(CEL-00112): Polina's choice may change them.
constexpr Color snake_colour = palette::green;
constexpr Color snake_belly{140, 206, 96, 255};
constexpr Color parrot_colour{226, 72, 58, 255};
constexpr Color parrot_belly = palette::pink;
constexpr Color wing_colour{214, 52, 44, 255};
constexpr Color wing_spot_colour = palette::blue;
constexpr Color beak_colour = palette::yellow;
constexpr Color perch_colour{155, 106, 62, 255};
constexpr Color eye_colour{30, 30, 30, 255};
constexpr Color shine_colour = palette::white;
constexpr Color cheek_colour = palette::pink;
constexpr Color tongue_colour = palette::red;
constexpr Color tear_colour = palette::tear;
constexpr int round_slices = 16;

constexpr float snake_depth = 0.35f;
constexpr int segment_count = 5;
constexpr float body_height = 0.2f;
constexpr float flat_height = 0.14f;
constexpr float head_size = 0.26f;
constexpr float sad_head_lift = 0.4f; // the sad head hangs low, its middle this far up
constexpr float head_length = head_size * 1.15f;
// Owner (2026-12-16): the head went into the pedestal. The nose is where the snake really ends
// (Pair::snake_length); the tail may stick out a little behind instead.
constexpr float tail_behind = 0.1f;
constexpr float hump_speed = 1.5f; // humps a second while crawling

constexpr float parrot_body = 0.32f;
constexpr float parrot_head = 0.22f;
constexpr float parrot_depth = 0.3f;

// A round felt piece filling the box `size` around `centre`.
void part(Vector3 centre, Vector3 size, Color colour)
{
    rlPushMatrix();
    rlTranslatef(centre.x, centre.y, centre.z);
    rlScalef(size.x, size.y, size.z);
    soft_sphere(Vector3{}, 0.5f, colour, round_slices);
    rlPopMatrix();
}

// A black bead eye with a white glint; squeezed when sad.
void bead_eye(Vector3 centre, float size, bool sad_face)
{
    part(centre, Vector3{size, sad_face ? size * 0.45f : size, size * 0.5f}, eye_colour);
    if (!sad_face)
    {
        part(Vector3{centre.x + size * 0.2f, centre.y + size * 0.2f, centre.z + size * 0.25f},
             Vector3{size * 0.35f, size * 0.35f, size * 0.2f}, shine_colour);
    }
}

void stick(Vector3 from, Vector3 to, float radius, Color colour)
{
    soft_cylinder(from, to, radius, radius, colour, round_slices);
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
    part(centre, Vector3{head_length, head_size * 1.1f, snake_depth * 1.05f}, colour);
    const Vector3 eye{centre.x + head_size * 0.22f, centre.y + head_size * 0.15f,
                      snake_depth / 2.0f - 0.01f};
    bead_eye(eye, 0.07f, sad_face);
    part(Vector3{centre.x + head_size * 0.3f, centre.y - head_size * 0.18f, eye.z - 0.01f},
         Vector3{0.06f, 0.04f, 0.02f}, cheek_colour);
    if (!sad_face)
    {
        part(Vector3{centre.x + head_size * 0.62f, centre.y - head_size * 0.2f, 0.0f},
             Vector3{0.1f, 0.025f, 0.04f}, tongue_colour);
    }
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
        part(Vector3{x, y + height / 2.0f, 0.0f},
             Vector3{width, height * 1.3f, snake_depth + (width - snake_depth) * (1.0f - k)},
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
    const float tail = x - length / 2.0f - tail_behind;
    const float head_x = x + length / 2.0f - head_length / 2.0f;
    const float segment = (head_x - tail) / segment_count;

    // The hump runs along the body while the pair crawls; pressed down it is gone.
    const float phase = static_cast<float>(std::fmod(time * hump_speed, 1.0));
    const int hump = pair.moving ? static_cast<int>(phase * (segment_count - 1)) : 2;
    for (int i = 0; i < segment_count; ++i)
    {
        const float sx = tail + segment * (static_cast<float>(i) + 0.5f);
        // The hump: the segment arches up, its neighbours half as much.
        float lift = 0.0f;
        if (!flat && pair.pose != Pose::FlyTogether)
        {
            const int from_hump = std::abs(i - hump);
            const float top = static_cast<float>(span.top - span.bottom) - height;
            lift = from_hump == 0 ? top : (from_hump == 1 ? top / 2.0f : 0.0f);
        }
        part(Vector3{sx, y + lift + height / 2.0f, 0.0f},
             Vector3{segment * 1.3f, height * 1.25f, snake_depth},
             i % 2 == 0 ? colour : snake_belly);
    }
    // Sad: the head droops down to the body, never away from it (owner, 2026-12-21).
    const float head_y = sad_face ? y + head_size * sad_head_lift
                                  : y + std::max(height, head_size) / 2.0f;
    draw_snake_head(Vector3{head_x, head_y, 0.0f}, colour, sad_face, pair.state_time);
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
    const Color belly = sad_face ? sad(parrot_belly) : parrot_belly;
    part(Vector3{0.0f, parrot_body / 2.0f + 0.04f, 0.0f},
         Vector3{parrot_body * 0.85f, parrot_body * 1.1f, parrot_depth}, body);
    part(Vector3{parrot_body * 0.12f, parrot_body / 2.0f + 0.02f, parrot_depth * 0.2f},
         Vector3{parrot_body * 0.55f, parrot_body * 0.8f, parrot_depth * 0.7f}, belly);
    const Vector3 head{parrot_body * 0.25f, parrot_body + parrot_head / 2.0f + 0.02f, 0.0f};
    part(head, Vector3{parrot_head * 1.1f, parrot_head * 1.1f, parrot_depth * 0.95f}, body);
    part(Vector3{head.x + parrot_head * 0.2f, head.y - 0.01f, parrot_depth * 0.2f},
         Vector3{parrot_head * 0.6f, parrot_head * 0.65f, parrot_depth * 0.7f}, belly);
    part(Vector3{head.x + parrot_head / 2.0f + 0.03f, head.y - 0.03f, 0.0f},
         Vector3{0.11f, 0.09f, 0.08f}, beak_colour);
    part(Vector3{-parrot_body * 0.5f, parrot_body * 0.25f, 0.0f}, Vector3{0.22f, 0.07f, 0.12f},
         wing);
    const Vector3 eye{head.x + 0.04f, head.y + 0.03f, parrot_depth * 0.45f};
    bead_eye(eye, 0.055f, sad_face);
    if (sad_face)
    {
        draw_tear(eye, seconds);
    }
    // The wings on both sides: folded along the body or raised up above the back.
    const float raise = wings * (0.28f + 0.1f * flap / 25.0f);
    for (const float side : {1.0f, -1.0f})
    {
        const Vector3 centre{-0.04f * wings, parrot_body * 0.55f + raise,
                             side * (parrot_depth / 2.0f + 0.03f)};
        part(centre, Vector3{0.24f + 0.08f * wings, 0.24f + 0.1f * wings, 0.05f}, wing);
        part(Vector3{centre.x + 0.02f, centre.y, centre.z + side * 0.025f},
             Vector3{0.08f, 0.08f, 0.02f}, sad_face ? sad(wing_spot_colour) : wing_spot_colour);
    }
    for (const float side : {1.0f, -1.0f})
    {
        part(Vector3{0.02f, 0.03f, side * 0.06f}, Vector3{0.08f, 0.06f, 0.07f}, parrot_belly);
    }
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
    stick(Vector3{x, 0.0f, perch_z}, Vector3{x, perch_height, perch_z}, 0.04f, perch_colour);
    stick(Vector3{x - 0.25f, perch_height, perch_z}, Vector3{x + 0.25f, perch_height, perch_z},
          0.03f, perch_colour);
    stick(Vector3{x, 0.0f, perch_z}, Vector3{x, 0.06f, perch_z}, 0.2f, perch_colour);
}

// The pictures of assets/sprites/snake_poses and parrot_poses in name order (cells.txt in
// art/snake_poses, art/parrot_poses).
constexpr float pixels_per_metre = 400.0f;

enum SnakePicture : std::size_t
{
    Coil,
    CrawlLow,
    CrawlHigh,
    Flat,
    InAir,
    SadSnake,
    SnakePictureCount,
};

enum ParrotPicture : std::size_t
{
    Sitting,
    WingsUp,
    WingsDown,
    Crouching,
    SadParrot,
    OnBack,
    ParrotPictureCount,
};

void put(const Texture2D& picture, Vector3 feet)
{
    draw_picture(picture, feet, static_cast<float>(picture.height) / pixels_per_metre, WHITE);
}

SnakePicture snake_picture(const Pair& pair, double time)
{
    if (is_sad(pair, Who::Snake))
    {
        return SadSnake;
    }
    switch (pair.pose)
    {
    case Pose::FlyTogether:
        return InAir;
    case Pose::Pressed:
    case Pose::ParrotUp:
    case Pose::Ducked:
        return Flat;
    case Pose::Normal:
    case Pose::WingsOpen:
        break;
    }
    const bool arched = pair.moving && std::fmod(time * hump_speed, 1.0) < 0.5;
    return arched ? CrawlHigh : CrawlLow;
}

ParrotPicture flapping(double time, double speed)
{
    return std::sin(time * speed * 2.0 * PI) > 0.0 ? WingsUp : WingsDown;
}

ParrotPicture parrot_picture(const Pair& pair, double time)
{
    if (is_sad(pair, Who::Parrot))
    {
        return pair.fell_off ? OnBack : SadParrot;
    }
    switch (pair.pose)
    {
    case Pose::WingsOpen:
        return flapping(time, 3.0);
    case Pose::FlyTogether:
    case Pose::ParrotUp:
        return flapping(time, 5.0);
    case Pose::Ducked:
    case Pose::Pressed:
        return Crouching;
    case Pose::Normal:
        break;
    }
    return pair.state == PairState::Greeting ? flapping(pair.state_time, 1.5) : Sitting;
}

// How much lower the snake's back is in the pictures than the parrot's feet are in the rules.
float back_drop(Pose pose)
{
    switch (pose)
    {
    case Pose::Normal:
    case Pose::WingsOpen:
        return 0.24f;
    case Pose::FlyTogether:
        return 0.11f;
    case Pose::Pressed:
    case Pose::Ducked:
        return 0.07f;
    case Pose::ParrotUp:
        break;
    }
    return 0.0f;
}

constexpr float parrot_back = 0.1f;
constexpr float snake_back = 0.05f; // the picture's middle behind the pair's: the tongue sticks out

void draw_together(const Pair& pair, const std::vector<Texture2D>& snake,
                   const std::vector<Texture2D>& parrot, double time)
{
    const float x = static_cast<float>(pair.x);
    const Vector3 floor{x - snake_back, static_cast<float>(pair.y), 0.0f};
    put(snake[snake_picture(pair, time)], floor);
    if (is_sad(pair, Who::Snake))
    {
        draw_tear(Vector3{x + 0.28f, floor.y + 0.17f, 0.02f}, pair.state_time);
    }
    const ParrotPicture picture = parrot_picture(pair, time);
    Vector3 feet{x - parrot_back, static_cast<float>(core::snake::parrot_span(pair).bottom), 0.0f};
    feet.y -= back_drop(pair.pose);
    if (picture == OnBack)
    {
        // Let go of A: the parrot slides off the snake's back and lies on the floor.
        constexpr double fall_time = 0.3;
        const float k = static_cast<float>(std::min(pair.state_time / fall_time, 1.0));
        feet = Vector3{feet.x - 0.35f * k, feet.y * (1.0f - k), 0.4f * k};
    }
    put(parrot[picture], feet);
    if (picture == SadParrot)
    {
        draw_tear(Vector3{feet.x + 0.06f, feet.y + 0.35f, 0.02f}, pair.state_time);
    }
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

void draw_pair(const Pair& pair, Props& props, double start_x, double time, double join_time)
{
    const std::vector<Texture2D>& snake = props.snake.textures();
    const std::vector<Texture2D>& parrot = props.parrot.textures();
    const bool pictures = snake.size() >= SnakePictureCount && parrot.size() >= ParrotPictureCount;
    const float perch_x = static_cast<float>(start_x - perch_offset);
    draw_perch(perch_x);
    const float x = static_cast<float>(pair.x);
    if (pair.state == PairState::Apart || pair.state == PairState::Joining)
    {
        const float k = pair.state == PairState::Apart
                            ? 0.0f
                            : static_cast<float>(std::clamp(pair.state_time / join_time, 0.0, 1.0));
        if (pictures)
        {
            const NoDepthWrites flat;
            put(snake[k < 0.7f ? Coil : CrawlLow], Vector3{x, 0.0f, 0.0f});
        }
        else
        {
            draw_coil(x, k, snake_colour);
        }
        // The parrot flies from the perch down onto the snake's back, towards the screen.
        const Vector3 from{perch_x, perch_height + 0.03f, perch_z};
        const Vector3 to{x - 0.1f, 0.45f, 0.0f};
        const float hop = 0.5f * std::sin(PI * k);
        const Vector3 feet{from.x + (to.x - from.x) * k, from.y + (to.y - from.y) * k + hop,
                           from.z + (to.z - from.z) * k};
        if (pictures)
        {
            const NoDepthWrites flat;
            put(parrot[k > 0.0f && k < 1.0f ? flapping(time, 5.0) : Sitting], feet);
            return;
        }
        draw_parrot_at(feet, k > 0.0f && k < 1.0f ? 1.0f : 0.0f, flap_of(time, 5.0), 0.0f, false,
                       0.0);
        return;
    }
    // Owner (2026-12-16): after a bump the pair bounces back a little, so the sad head lies in
    // front of the thing it hit instead of inside it.
    constexpr double recoil = 0.3;
    constexpr double recoil_time = 0.15;
    constexpr double drop_time = 0.25;
    Pair shown = pair;
    if (pair.state == PairState::Hit)
    {
        shown.x -= recoil * std::min(pair.state_time / recoil_time, 1.0);
        // Hit in the air: the pair drops down to the floor together, the head stays on.
        shown.y *= 1.0 - std::min(pair.state_time / drop_time, 1.0);
    }
    if (pictures)
    {
        const NoDepthWrites flat;
        draw_together(shown, snake, parrot, time);
        return;
    }
    draw_snake(shown, time);
    draw_parrot(shown, time);
}

} // namespace ce::render::snake
