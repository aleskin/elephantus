#include "render/minigames/common/shout_bubble.hpp"

#include "render/text.hpp"

#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ce::render
{

namespace
{

constexpr float pop_time = 0.18f;
constexpr float fade_time = 0.3f;
constexpr int text_size = 44;
constexpr std::size_t spikes = 14;
constexpr float spike = 0.8f; // how deep the bubble is between its spikes
constexpr float border = 5.0f;
// From the mouth to the middle of the bubble: the first place that is free.
constexpr float up = 105.0f;
constexpr float low_up = 50.0f;
constexpr float aside = 95.0f;
constexpr float far_aside = 130.0f;
constexpr float farthest_aside = 270.0f;
// What a bubble takes, from its middle to the middle of the next one.
constexpr Vector2 room{175.0f, 88.0f};
constexpr float tilt = 7.0f; // degrees
constexpr float tail_width = 25.0f;
constexpr float tail_length = 0.85f; // not quite to the mouth
// Under the status and the lives of the HUD.
constexpr float highest = 170.0f;
constexpr Color ink{70, 30, 20, 255};

void draw_burst(Vector2 half, Color colour)
{
    std::array<Vector2, spikes * 2 + 2> fan{};
    for (std::size_t i = 1; i < fan.size(); ++i)
    {
        // Against the clock, as raylib wants its triangles.
        const float angle = -PI * static_cast<float>(i - 1) / static_cast<float>(spikes);
        const float out = i % 2 == 0 ? spike : 1.0f;
        fan[i] = {half.x * out * std::cos(angle), half.y * out * std::sin(angle)};
    }
    DrawTriangleFan(fan.data(), static_cast<int>(fan.size()), colour);
}

void draw_bubble(const ShoutBubble& shout, Vector2 middle)
{
    // Pops out a little bigger than it stays.
    const float pop = shout.age < pop_time ? 1.15f * shout.age / pop_time : 1.0f;
    const float alpha = std::min(1.0f, (shout_time - shout.age) / fade_time);
    const float half_text = static_cast<float>(measure_text(shout.word, text_size)) / 2.0f;
    const Vector2 half{half_text * 1.35f + 14.0f, static_cast<float>(text_size) * 0.95f};
    const Color dark = Fade(ink, alpha);
    const Vector2 way{shout.mouth.x - middle.x, shout.mouth.y - middle.y};
    const float length = std::max(1.0f, std::hypot(way.x, way.y));
    const Vector2 across{way.y / length * tail_width, -way.x / length * tail_width};

    rlPushMatrix();
    rlTranslatef(middle.x, middle.y, 0.0f);
    rlScalef(pop, pop, 1.0f);
    DrawTriangle(Vector2{-across.x, -across.y}, Vector2{way.x * tail_length, way.y * tail_length},
                 across, dark);
    rlRotatef(shout.side < 0.0f ? -tilt : tilt, 0.0f, 0.0f, 1.0f);
    draw_burst({half.x + border, half.y + border}, dark);
    draw_burst(half, Fade(shout.colour, alpha));
    draw_text(shout.word, static_cast<int>(-half_text), -text_size / 2, text_size, dark);
    rlPopMatrix();
}

} // namespace

void draw_shouts(std::span<const ShoutBubble> shouts)
{
    std::vector<Vector2> taken;
    for (const ShoutBubble& shout : shouts)
    {
        // From the mouth.
        const std::array<Vector2, 10> places = {{{shout.side * aside, up},
                                                 {-shout.side * aside, up},
                                                 {far_aside, low_up},
                                                 {-far_aside, low_up},
                                                 {far_aside, 0.0f},
                                                 {-far_aside, 0.0f},
                                                 {far_aside, -low_up},
                                                 {-far_aside, -low_up},
                                                 {farthest_aside, 0.0f},
                                                 {-farthest_aside, 0.0f}}};
        const auto middle_at = [&shout](Vector2 mouth, Vector2 place)
        {
            return Vector2{mouth.x + place.x, std::max(highest, shout.mouth.y - place.y)};
        };
        const auto place = std::ranges::find_if(
            places,
            [&](Vector2 one)
            {
                const Vector2 middle = middle_at(shout.first_mouth, one);
                return std::ranges::none_of(taken,
                                            [&](Vector2 other)
                                            {
                                                return std::abs(middle.x - other.x) < room.x &&
                                                       std::abs(middle.y - other.y) < room.y;
                                            });
            });
        if (place == places.end())
        {
            continue;
        }
        taken.push_back(middle_at(shout.first_mouth, *place));
        if (shout.age > 0.0f && shout.age < shout_time)
        {
            draw_bubble(shout, middle_at(shout.mouth, *place));
        }
    }
}

} // namespace ce::render
