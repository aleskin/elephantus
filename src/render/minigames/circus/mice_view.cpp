#include "render/minigames/circus/mice_view.hpp"

#include "render/minigames/common/stage.hpp"
#include "render/soft_shapes.hpp"

#include <raylib.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

namespace ce::render::circus
{

namespace
{

constexpr double visible_half_width = 18.0;
constexpr float mouse_height = 0.45f;
constexpr float pixels_per_metre = 400.0f; // art/mouse_poses/cells.txt
constexpr float shadow_half_width = 0.22f;
constexpr float shadow_half_depth = 0.12f;
constexpr float steps_per_second = 14.0f;
constexpr float hop = 0.04f;
constexpr Color stand_in{150, 150, 160, 255};

// Where each mouse runs: metres behind the nose of the pack and towards the screen. Polina's
// pack is a little heap, not a queue.
struct Place
{
    float back;
    float z;
};
constexpr std::array<Place, 5> places{{
    {0.25f, 0.25f},
    {0.7f, 0.1f},
    {1.15f, 0.3f},
    {1.6f, 0.15f},
    {2.05f, 0.28f},
}};

void draw_pack(const core::circus::MicePack& pack, const std::vector<Texture2D>& steps,
               double focus_x, double end_x, double time)
{
    if (pack.state == core::circus::PackState::Waiting ||
        std::abs(pack.front - focus_x) > visible_half_width + core::circus::Mice::length)
    {
        return;
    }
    for (std::size_t i = 0; i < places.size(); ++i)
    {
        const float x = static_cast<float>(pack.front) - places[i].back;
        if (x >= end_x)
        {
            continue;
        }
        const float phase = static_cast<float>(time) * steps_per_second + static_cast<float>(i);
        const float lift = hop * std::abs(std::sin(phase * 1.7f));
        draw_floor_shadow(x, shadow_half_width, shadow_half_depth);
        const Vector3 feet{x, lift, line_middle + places[i].z};
        if (steps.empty())
        {
            DrawSphere(Vector3{feet.x, feet.y + mouse_height / 2.0f, feet.z}, mouse_height / 2.0f,
                       stand_in);
            continue;
        }
        const std::size_t step = static_cast<std::size_t>(phase) % steps.size();
        const NoDepthWrites flat;
        draw_picture(steps[step], feet, static_cast<float>(steps[step].height) / pixels_per_metre,
                     WHITE);
    }
}

} // namespace

void draw_mice(const std::vector<core::circus::MicePack>& packs, SpriteSet& pictures,
               double focus_x, double end_x, double time)
{
    for (const core::circus::MicePack& pack : packs)
    {
        draw_pack(pack, pictures.textures(), focus_x, end_x, time);
    }
}

void draw_mice_of_lane(const std::vector<core::circus::MicePack>& packs, int lane,
                       SpriteSet& pictures, double focus_x, double time)
{
    for (const core::circus::MicePack& pack : packs)
    {
        if (!pack.mice.lane || *pack.mice.lane == lane)
        {
            draw_pack(pack, pictures.textures(), focus_x, std::numeric_limits<double>::infinity(),
                      time);
        }
    }
}

} // namespace ce::render::circus
