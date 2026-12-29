#include "render/minigames/circus/elephant_view.hpp"

#include "render/palette.hpp"
#include "render/soft_shapes.hpp"
#include "render/sprites.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <string_view>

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

// Getting up from four legs onto two (CEL-00073): the block grows from the standing
// shape into the upright one, the head comes up last.
void draw_rising(const core::circus::Elephant& elephant)
{
    const float x = static_cast<float>(elephant.x);
    const float k = static_cast<float>(std::clamp(elephant.rise, 0.0, 1.0));
    const float length = static_cast<float>(core::circus::Elephant::length);
    const float height = static_cast<float>(core::circus::Elephant::height);
    const float width = length + (upright_width - length) * k;
    const float tall = height + (upright_height - height) * k;
    block(Vector3{x, tall / 2.0f, 0.0f}, width, tall, body_color);
    if (k > 0.5f)
    {
        const float head = head_size * (k - 0.5f) * 2.0f;
        block(Vector3{x + width / 2.0f, tall - head / 2.0f, 0.0f}, head, head, body_color);
    }
}

// The fall (owner, 2026-12-01, CEL-00088): the elephant lies flat on its belly - legs
// spread out on the floor, head and trunk down. It hurts, so it cries (owner, 2026-12-02).
// TODO(CEL-00088): Polina says how sadness looks (ears, face).
constexpr float fallen_body_height = 0.55f;
constexpr float fallen_leg_length = 0.45f;
constexpr float fallen_leg_width = 0.22f;
constexpr float fallen_trunk_length = 0.6f;

void flat_part(Vector3 centre, Vector3 size, Color color)
{
    DrawCube(centre, size.x, size.y, size.z, color);
    DrawCubeWires(centre, size.x, size.y, size.z, edge_color);
}

constexpr Color eye_color{20, 20, 20, 255};
constexpr Color tear_color = palette::tear;
constexpr double tear_fall_time = 0.7;
constexpr int tear_slices = 16;

// Tears roll from the eye down to the floor, one after another, and make a little puddle.
void draw_tears(Vector3 eye, double seconds)
{
    for (const double delay : {0.0, tear_fall_time / 2.0})
    {
        const float k =
            static_cast<float>(std::fmod(seconds + delay, tear_fall_time) / tear_fall_time);
        const float y = eye.y - 0.06f - (eye.y - 0.06f) * k * k;
        soft_sphere(Vector3{eye.x, y, eye.z + 0.02f}, 0.045f, tear_color, tear_slices);
    }
    const float puddle = 0.1f + 0.25f * static_cast<float>(std::min(seconds, 2.0) / 2.0);
    soft_cylinder(Vector3{eye.x, 0.0f, eye.z + 0.15f}, Vector3{eye.x, 0.01f, eye.z + 0.15f},
                  puddle / 2.0f, puddle / 2.0f, tear_color, tear_slices);
}

void draw_fallen(float x, double seconds)
{
    const float length = static_cast<float>(core::circus::Elephant::length);
    const float half = length / 2.0f;
    const float leg_z = body_depth / 2.0f - fallen_leg_width / 2.0f;
    const float leg_y = fallen_leg_width / 2.0f;
    block(Vector3{x, fallen_body_height / 2.0f, 0.0f}, length, fallen_body_height, fallen_color);
    for (const float z : {leg_z, -leg_z})
    {
        flat_part(Vector3{x - half - fallen_leg_length / 2.0f, leg_y, z},
                  Vector3{fallen_leg_length, fallen_leg_width, fallen_leg_width}, fallen_color);
        flat_part(
            Vector3{x + half - fallen_leg_length / 2.0f, leg_y, z + (z > 0.0f ? 0.3f : -0.3f)},
            Vector3{fallen_leg_length, fallen_leg_width, fallen_leg_width}, fallen_color);
    }
    const float head_x = x + half + head_size / 2.0f;
    block(Vector3{head_x, head_size / 2.0f, 0.0f}, head_size, head_size, fallen_color);
    flat_part(Vector3{head_x + head_size / 2.0f + fallen_trunk_length / 2.0f, 0.06f, 0.0f},
              Vector3{fallen_trunk_length, 0.12f, 0.16f}, fallen_color);
    // A shut, sad eye on the side of the head.
    const Vector3 eye{head_x + 0.08f, head_size * 0.65f, body_depth / 2.0f + 0.01f};
    DrawCube(eye, 0.14f, 0.03f, 0.02f, eye_color);
    draw_tears(eye, seconds);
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

// The greeting on the podium (CEL-00070): turns to the audience, bows, then waves a front
// leg until A. TODO(CEL-00070): Polina chooses - bow, wave or both; the timing is a guess.
constexpr float turn_time = 0.4f;
constexpr float bow_time = 0.9f;
constexpr float cup_time = 0.7f;
constexpr float bow_angle = 40.0f;
constexpr float wave_speed = 2.0f; // waves a second
constexpr float wave_angle = 35.0f;
constexpr float arm_length = 0.8f;
constexpr float arm_width = 0.24f;

struct GreetingPose
{
    float turn = 0.0f; // degrees about the vertical, -90 faces the camera
    float bow = 0.0f;  // degrees, bending towards the audience
    float wave = 0.0f; // degrees of the raised front leg, 0 - down along the body
};

GreetingPose greeting_pose(double seconds)
{
    const float t = static_cast<float>(seconds);
    GreetingPose pose;
    pose.turn = -90.0f * std::clamp(t / turn_time, 0.0f, 1.0f);
    const float bow = (t - turn_time) / bow_time;
    if (bow > 0.0f && bow < 1.0f)
    {
        pose.bow = bow_angle * std::sin(PI * bow);
    }
    const float wave = t - turn_time - bow_time;
    if (wave > 0.0f)
    {
        const float raise = std::clamp(wave / 0.3f, 0.0f, 1.0f);
        pose.wave = raise * (140.0f + wave_angle * std::sin(2.0f * PI * wave_speed * wave));
    }
    return pose;
}

// Turns and bends about the feet; what is drawn inside faces +x as usual.
void push_greeting(const core::circus::Elephant& elephant, const GreetingPose& pose)
{
    rlPushMatrix();
    rlTranslatef(static_cast<float>(elephant.x), static_cast<float>(elephant.y), 0.0f);
    rlRotatef(pose.turn, 0.0f, 1.0f, 0.0f);
    rlRotatef(-pose.bow, 0.0f, 0.0f, 1.0f);
}

void draw_greeting(const core::circus::Elephant& elephant)
{
    const GreetingPose pose = greeting_pose(elephant.greeting);
    push_greeting(elephant, pose);
    draw_upright(0.0f, 0.0f);
    // The front leg on the elephant's left: towards -x on the screen once it faces us.
    const float shoulder_y = upright_height * 0.75f;
    const float shoulder_z = body_depth / 2.0f + arm_width / 2.0f;
    rlPushMatrix();
    rlTranslatef(0.0f, shoulder_y, shoulder_z);
    rlRotatef(-pose.wave, 1.0f, 0.0f, 0.0f);
    DrawCube(Vector3{0.0f, -arm_length / 2.0f, 0.0f}, arm_width, arm_length, arm_width, body_color);
    DrawCubeWires(Vector3{0.0f, -arm_length / 2.0f, 0.0f}, arm_width, arm_length, arm_width,
                  edge_color);
    rlPopMatrix();
    rlPopMatrix();
}

// The model leans back about the back of its hind feet onto two legs; the hind legs turn back
// to stand straight and step «топ-топ» as far as it walks (owner, 2026-12-15: it slid). Ears,
// trunk and tail sway by themselves. When fallen it lies on its belly, legs spread out.
constexpr float walk_lean = 60.0f;
constexpr float hind_feet_back = 0.59f; // from the middle of the body
// How much the straightened hind legs would sink into the floor; the model goes up by it.
constexpr float upright_lift = 0.09f;
constexpr float stride = 0.7f; // metres for a step of both hind legs
constexpr float step_swing = 16.0f;
constexpr float step_lift = 0.13f;
constexpr float arm_swing = 22.0f;
constexpr float salto_tuck = 45.0f;
constexpr float fallen_spread = 75.0f;
constexpr float fallen_sink = 0.38f;
constexpr float fallen_tilt = -8.0f;
constexpr Color model_fallen_tint{255, 185, 185, 255};
// Where the eye of assets/models/elephant.parts.txt ends up in the fallen pose.
constexpr Vector3 fallen_model_eye{1.04f, 0.54f, 0.33f};

class Pose
{
public:
    void add(std::string_view name, float swing, Vector3 shift = {})
    {
        if (count_ < moves_.size())
        {
            moves_[count_++] = PartMove{name, swing, shift};
        }
    }

    std::span<const PartMove> moves() const
    {
        return std::span<const PartMove>{moves_.data(), count_};
    }

private:
    std::array<PartMove, 16> moves_{};
    std::size_t count_ = 0;
};

float wave(double seconds, double per_second, double offset = 0.0)
{
    return static_cast<float>(std::sin(2.0 * PI * (seconds * per_second + offset)));
}

void add_idle(Pose& pose, double seconds, float speed)
{
    pose.add("ear_near", 10.0f * wave(seconds, 0.7 * speed));
    pose.add("ear_far", -10.0f * wave(seconds, 0.7 * speed));
    pose.add("trunk_top", 6.0f * wave(seconds, 0.5 * speed, 0.2));
    pose.add("trunk_tip", 14.0f * wave(seconds, 0.5 * speed, 0.45));
    pose.add("tail", 18.0f * wave(seconds, 1.1 * speed));
}

// `up` 0 on four legs, 1 on two; `x` is how far it went, for the steps.
void add_upright(Pose& pose, float up, float x)
{
    const float lean = walk_lean * up;
    const float turn = lean * DEG2RAD;
    const float phase = 2.0f * PI * x / stride;
    const char* legs[] = {"leg_back_near", "leg_back_far"};
    for (int i = 0; i < 2; ++i)
    {
        const float s = std::sin(phase + PI * static_cast<float>(i)) * up;
        const float lift = step_lift * std::max(0.0f, s);
        // Straight up in the world is this in the leaning body.
        pose.add(legs[i], -lean + step_swing * s,
                 Vector3{lift * std::sin(turn), lift * std::cos(turn), 0.0f});
    }
    pose.add("leg_front_near", arm_swing * std::sin(phase + PI) * up);
    pose.add("leg_front_far", arm_swing * std::sin(phase) * up);
}

void draw_with_model(const core::circus::Elephant& elephant, const GameModel& model, double seconds)
{
    const float x = static_cast<float>(elephant.x);
    const float y = static_cast<float>(elephant.y);
    const Vector3 feet{x, y, 0.0f};
    Pose pose;
    switch (elephant.state)
    {
    case core::circus::ElephantState::Standing:
        add_idle(pose, seconds, 1.0f);
        draw_model(model, feet, feet, 0.0f, WHITE, pose.moves());
        break;
    case core::circus::ElephantState::Rising:
    case core::circus::ElephantState::Walking:
    {
        const bool walking = elephant.state == core::circus::ElephantState::Walking;
        const float up = walking ? 1.0f : static_cast<float>(std::clamp(elephant.rise, 0.0, 1.0));
        add_idle(pose, seconds, walking ? 2.0f : 1.0f);
        add_upright(pose, up, x);
        const Vector3 raised{x, y + upright_lift * up, 0.0f};
        draw_model(model, raised, Vector3{x - hind_feet_back, raised.y, 0.0f}, walk_lean * up,
                   WHITE, pose.moves());
        break;
    }
    case core::circus::ElephantState::Jumping:
        add_idle(pose, seconds, 2.5f);
        pose.add("leg_front_near", -salto_tuck);
        pose.add("leg_front_far", -salto_tuck);
        pose.add("leg_back_near", salto_tuck);
        pose.add("leg_back_far", salto_tuck);
        draw_model(model, feet, Vector3{x, static_cast<float>(elephant.centre_y()), 0.0f},
                   salto_angle(elephant), WHITE, pose.moves());
        break;
    case core::circus::ElephantState::Fallen:
    {
        pose.add("leg_front_near", fallen_spread);
        pose.add("leg_front_far", fallen_spread);
        pose.add("leg_back_near", -fallen_spread);
        pose.add("leg_back_far", -fallen_spread);
        pose.add("tail", -40.0f);
        pose.add("ear_near", -15.0f);
        pose.add("ear_far", 15.0f);
        const Vector3 lying{x, -fallen_sink, 0.0f};
        draw_model(model, lying, lying, fallen_tilt, model_fallen_tint, pose.moves());
        draw_tears(Vector3{x + fallen_model_eye.x, fallen_model_eye.y, fallen_model_eye.z},
                   seconds);
        break;
    }
    case core::circus::ElephantState::Greeting:
    {
        const GreetingPose greeting = greeting_pose(elephant.greeting);
        add_idle(pose, seconds, 1.5f);
        pose.add("leg_front_near", greeting.wave);
        push_greeting(elephant, greeting);
        draw_model(model, Vector3{}, Vector3{}, 0.0f, WHITE, pose.moves());
        rlPopMatrix();
        break;
    }
    }
}

// assets/sprites/elephant_poses in name order: art/elephant_poses/cells.txt.
enum Picture : std::size_t
{
    OnFour,
    GettingUp,
    StepA,
    Passing,
    StepB,
    Ball,
    Lying,
    Front,
    Bow,
    Wave,
    PictureCount,
};
constexpr float pixels_per_metre = 200.0f; // as in cells.txt
constexpr float picture_stride = 1.5f;     // metres for both steps
constexpr float step_bob = 0.05f;
constexpr double getting_up_from = 0.2;
constexpr double upright_from = 0.8;
constexpr Vector3 picture_fallen_eye{0.25f, 0.24f, 0.05f};

float metres_high(const Texture2D& picture)
{
    return static_cast<float>(picture.height) / pixels_per_metre;
}

Picture walking_picture(float x)
{
    constexpr std::array<Picture, 4> cycle{StepA, Passing, StepB, Passing};
    const float phase = x / picture_stride - std::floor(x / picture_stride);
    return cycle[static_cast<std::size_t>(phase * cycle.size()) % cycle.size()];
}

Picture rising_picture(double rise)
{
    if (rise < getting_up_from)
    {
        return OnFour;
    }
    return rise < upright_from ? GettingUp : Passing;
}

Picture greeting_picture(double seconds)
{
    const double bowing = seconds - turn_time;
    if (bowing < 0.0)
    {
        return Passing;
    }
    if (bowing < bow_time)
    {
        return Bow;
    }
    const double waves = (bowing - bow_time) * wave_speed;
    return waves - std::floor(waves) < 0.5 ? Wave : Front;
}

void draw_ball(const core::circus::Elephant& elephant, const Texture2D& picture)
{
    const float height = metres_high(picture);
    rlPushMatrix();
    rlTranslatef(static_cast<float>(elephant.x), static_cast<float>(elephant.y) + height / 2.0f,
                 0.0f);
    rlRotatef(salto_angle(elephant), 0.0f, 0.0f, 1.0f);
    draw_picture(picture, Vector3{0.0f, -height / 2.0f, 0.0f}, height, WHITE);
    rlPopMatrix();
}

void draw_with_pictures(const core::circus::Elephant& elephant, const std::vector<Texture2D>& poses,
                        double seconds, bool with_cup)
{
    const NoDepthWrites flat;
    Vector3 feet{static_cast<float>(elephant.x), static_cast<float>(elephant.y), 0.0f};
    Picture picture = OnFour;
    switch (elephant.state)
    {
    case core::circus::ElephantState::Standing:
        break;
    case core::circus::ElephantState::Rising:
        picture = rising_picture(elephant.rise);
        break;
    case core::circus::ElephantState::Walking:
        picture = walking_picture(feet.x);
        feet.y += picture == Passing ? step_bob : 0.0f;
        break;
    case core::circus::ElephantState::Jumping:
        draw_ball(elephant, poses[Ball]);
        return;
    case core::circus::ElephantState::Fallen:
        picture = Lying;
        feet.y = 0.0f;
        break;
    case core::circus::ElephantState::Greeting:
        picture = with_cup ? Front : greeting_picture(elephant.greeting);
        break;
    }
    draw_picture(poses[picture], feet, metres_high(poses[picture]), WHITE);
    if (picture == Lying)
    {
        const Vector3 eye = picture_fallen_eye;
        draw_tears(Vector3{feet.x + eye.x, eye.y, eye.z}, seconds);
    }
}

} // namespace

void draw_flying_tears(const core::circus::Elephant& elephant, double seconds)
{
    constexpr int drops = 5;
    constexpr double flight = 0.8;
    // In a jump he is a ball, the eyes are nowhere: the tears fly from its middle.
    const bool ball = elephant.state == core::circus::ElephantState::Jumping;
    // From the eyes on four legs to the eyes on two, as he gets up.
    const float up = elephant.on_two_legs() ? 1.0f : static_cast<float>(elephant.rise);
    const float eye_x =
        static_cast<float>(elephant.x) + (ball ? 0.0f : std::lerp(0.35f, 0.12f, up));
    const float eye_y =
        ball ? static_cast<float>(elephant.centre_y()) : std::lerp(0.95f, 1.25f, up);
    for (int i = 0; i < drops; ++i)
    {
        const float t = static_cast<float>(std::fmod(seconds + flight * i / drops, flight));
        const float y = eye_y + 1.6f * t - 5.0f * t * t;
        soft_sphere(Vector3{eye_x - 1.6f * t, std::max(0.05f, y), 0.3f}, 0.06f, tear_color,
                    tear_slices);
    }
}

float record_cup_taken(const core::circus::Elephant& elephant)
{
    if (elephant.state != core::circus::ElephantState::Greeting)
    {
        return 0.0f;
    }
    const float since_bow = static_cast<float>(elephant.greeting) - turn_time - bow_time;
    return std::clamp(since_bow / cup_time, 0.0f, 1.0f);
}

float elephant_feet_x(const core::circus::Elephant& elephant, const std::vector<Texture2D>& poses,
                      const GameModel* model)
{
    const float x = static_cast<float>(elephant.x);
    if (poses.size() >= PictureCount || model == nullptr)
    {
        return x;
    }
    switch (elephant.state)
    {
    case core::circus::ElephantState::Walking:
        return x - hind_feet_back;
    case core::circus::ElephantState::Rising:
        return x - hind_feet_back * static_cast<float>(std::clamp(elephant.rise, 0.0, 1.0));
    default:
        return x;
    }
}

void draw_elephant(const core::circus::Elephant& elephant, const std::vector<Texture2D>& poses,
                   const GameModel* model, double seconds, bool with_cup)
{
    if (poses.size() >= PictureCount)
    {
        draw_with_pictures(elephant, poses, seconds, with_cup);
        return;
    }
    if (model != nullptr)
    {
        draw_with_model(elephant, *model, seconds);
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
    case core::circus::ElephantState::Rising:
        draw_rising(elephant);
        break;
    case core::circus::ElephantState::Walking:
        draw_upright(x, static_cast<float>(elephant.y));
        break;
    case core::circus::ElephantState::Jumping:
        draw_salto(elephant);
        break;
    case core::circus::ElephantState::Fallen:
        draw_fallen(x, seconds);
        break;
    case core::circus::ElephantState::Greeting:
        draw_greeting(elephant);
        break;
    }
}

} // namespace ce::render::circus
