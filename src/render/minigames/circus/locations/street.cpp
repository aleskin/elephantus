#include "render/minigames/circus/lanes.hpp"
#include "render/minigames/circus/locations/location.hpp"
#include "render/minigames/common/felt.hpp"
#include "render/palette.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace ce::render::circus
{

namespace
{

// Owner (2026-12-29, CEL-00027): the elephant walks past the houses of Polina's drawings, and from
// the windows of half of the houses our spectators smile. The orange ground with its circles, the
// pastel sky with yellow stars and the tree with windows are from her drawing
// art/original/girl_and_squirrel.jpg.
constexpr Color ground{236, 132, 58, 255};
constexpr Color ground_circle{214, 84, 40, 255};
constexpr Color pavement{250, 196, 120, 255};
constexpr Color lane_mark = palette::white;
constexpr Color sky_top{112, 92, 190, 255};
constexpr Color sky_bottom{178, 214, 240, 255};

constexpr float margin = 24.0f;
constexpr float ground_front_z = 11.0f;
constexpr float sky_z = -16.0f;
constexpr float sky_height = 13.0f;
constexpr float houses_z = -4.2f;
constexpr float house_step = 5.2f;
constexpr float house_height = 4.0f;
constexpr float tree_height = 5.4f;
constexpr int tree_every = 4;
constexpr float mark_step = 2.0f;
constexpr float mark_length = 1.0f;
constexpr float mark_width = 0.1f;
constexpr float circle_step = 3.7f;
constexpr float star_step = 3.1f;
constexpr float finish_width = 0.35f;
// What is farther than this from the middle of the screen is out of sight.
constexpr float visible_half_width = 16.0f;
// A person is a little wider than the glass: the hair goes behind the frame.
constexpr float face_zoom = 1.1f;
constexpr float down_to_chin = 0.94f;
constexpr float peek_speed = 1.6f;
constexpr float peek_share = 0.06f;
constexpr float wide_picture = 1.4f;

// The glass of the windows in the pictures of assets/sprites/house and tree_house, in shares of
// the picture from its top left corner.
using Windows = std::array<Rectangle, 3>;
constexpr std::array<Windows, 3> house_windows = {{
    {{{0.180f, 0.392f, 0.210f, 0.187f}, {0.530f, 0.386f, 0.257f, 0.207f}}},
    {{{0.201f, 0.414f, 0.205f, 0.174f}, {0.569f, 0.423f, 0.198f, 0.180f}}},
    {{{0.221f, 0.411f, 0.197f, 0.176f}, {0.590f, 0.419f, 0.186f, 0.176f}}},
}};
constexpr Windows tree_windows = {{{0.207f, 0.237f, 0.126f, 0.111f},
                                   {0.518f, 0.320f, 0.141f, 0.111f},
                                   {0.803f, 0.231f, 0.116f, 0.111f}}};

struct Range
{
    float from;
    float to;
};

std::uint32_t hash_of(int number)
{
    std::uint32_t value = static_cast<std::uint32_t>(number) * 7919U + 0x9e3779b9U;
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    return value;
}

// Every thing that stands `step` apart and can be seen, by its number.
template <typename Draw> void each_seen(Range seen, float step, const Draw& draw)
{
    const int last = static_cast<int>(std::ceil(seen.to / step));
    for (int i = static_cast<int>(std::floor(seen.from / step)); i <= last; ++i)
    {
        draw(i, static_cast<float>(i) * step);
    }
}

void draw_sky(float focus_x)
{
    const float half = visible_half_width * 2.5f;
    rlBegin(RL_QUADS);
    rlColor4ub(sky_top.r, sky_top.g, sky_top.b, 255);
    rlVertex3f(focus_x - half, sky_height, sky_z);
    rlColor4ub(sky_bottom.r, sky_bottom.g, sky_bottom.b, 255);
    rlVertex3f(focus_x - half, 0.0f, sky_z);
    rlVertex3f(focus_x + half, 0.0f, sky_z);
    rlColor4ub(sky_top.r, sky_top.g, sky_top.b, 255);
    rlVertex3f(focus_x + half, sky_height, sky_z);
    rlEnd();
    each_seen({focus_x - half, focus_x + half}, star_step,
              [](int i, float x)
              {
                  const float up = static_cast<float>(hash_of(i) % 100U) / 100.0f;
                  draw_star(Vector3{x, 6.6f + 3.4f * up, sky_z + 0.1f}, 0.32f + 0.12f * up,
                            palette::yellow);
              });
}

void draw_ground(Range all, Range seen, StageLine stage)
{
    const float middle = (all.from + all.to) / 2.0f;
    const float length = all.to - all.from;
    DrawPlane(Vector3{middle, -0.02f, (ground_front_z + sky_z) / 2.0f},
              Vector2{length, ground_front_z - sky_z}, ground);
    const float half = lane_step * 1.5f;
    each_seen(seen, circle_step,
              [&](int i, float x)
              {
                  const float r = 0.3f + 0.15f * static_cast<float>(hash_of(i) % 3U);
                  const bool front = i % 2 == 0;
                  const float z = front ? stage.z + half + 0.9f : houses_z + 0.9f;
                  DrawCylinder(Vector3{x, -0.018f, z}, r, r, 0.004f, 20, ground_circle);
              });
    DrawPlane(Vector3{middle, -0.01f, stage.z}, Vector2{length, half * 2.0f}, pavement);
    each_seen(seen, mark_step,
              [&](int, float x)
              {
                  for (const float side : {-0.5f, 0.5f})
                  {
                      DrawPlane(Vector3{x, 0.0f, stage.z + side * lane_step},
                                Vector2{mark_length, mark_width}, lane_mark);
                  }
              });
}

// Somebody looks out of the window: the head and as much under it as the glass is high. With `peek`
// the head goes down behind the sill.
void draw_face(const Texture2D& person, Vector3 centre, Vector2 glass, float peek)
{
    const float shape = static_cast<float>(person.width) / static_cast<float>(person.height);
    // How much of the picture is seen from the top down: as wide as the glass, but the smile and
    // the chin always; then a wide window has free glass on both sides.
    const float height = std::clamp(shape * glass.y / glass.x / face_zoom, down_to_chin, 1.0f);
    const float metres = glass.y / height; // of the whole picture
    const float width = std::min(1.0f, glass.x / (metres * shape));
    const float hidden = metres * peek;
    draw_picture_part(person, Rectangle{(1.0f - width) / 2.0f, 0.0f, width, height - peek},
                      Vector3{centre.x, centre.y - hidden / 2.0f, centre.z},
                      Vector2{metres * shape * width, glass.y - hidden}, WHITE);
}

std::vector<const Texture2D*> single_people(Audience& audience)
{
    std::vector<const Texture2D*> people;
    for (const Texture2D& person : audience.people())
    {
        if (static_cast<float>(person.width) < wide_picture * static_cast<float>(person.height))
        {
            people.push_back(&person);
        }
    }
    return people;
}

void draw_house(const Texture2D& picture, std::span<const Rectangle> windows, float x, float height,
                int number, const std::vector<const Texture2D*>& people, double time)
{
    draw_picture(picture, Vector3{x, 0.0f, houses_z}, height, WHITE);
    if (people.empty())
    {
        return;
    }
    const float width = height * static_cast<float>(picture.width) / picture.height;
    for (std::size_t i = 0; i < windows.size(); ++i)
    {
        const Rectangle& glass = windows[i];
        if (glass.width <= 0.0f)
        {
            continue;
        }
        const Vector3 centre{x + (glass.x + glass.width / 2.0f - 0.5f) * width,
                             (1.0f - glass.y - glass.height / 2.0f) * height, houses_z + 0.02f};
        const float phase = static_cast<float>(number) + 2.0f * static_cast<float>(i);
        const float peek =
            peek_share * (0.5f + 0.5f * std::sin(static_cast<float>(time) * peek_speed + phase));
        // Neighbours differ: the next window takes the next person.
        const std::size_t who = static_cast<std::size_t>(number * 3) + i;
        draw_face(*people[who % people.size()], centre,
                  Vector2{glass.width * width, glass.height * height}, peek);
    }
}

} // namespace

void draw_street(const core::circus::LevelData& level, const PlaceContext& context)
{
    const float length = static_cast<float>(level.length);
    const Range all{-margin, length + margin};
    const Range seen{std::max(all.from, context.focus_x - visible_half_width),
                     std::min(all.to, context.focus_x + visible_half_width)};
    draw_sky(context.focus_x);
    draw_ground(all, seen, context.stage);

    Props& props = context.props;
    const std::vector<Texture2D>& houses = props.house.textures();
    const std::vector<Texture2D>& trees = props.tree_house.textures();
    const std::vector<const Texture2D*> people = single_people(props.audience);
    const std::vector<const Texture2D*> nobody;
    each_seen(seen, house_step,
              [&](int i, float x)
              {
                  // From 0 whatever side of the start it is on.
                  const int number = i + 1000;
                  // Every other house and every other tree, whatever the colour.
                  const auto& inside = (number + number / tree_every) % 2 == 0 ? people : nobody;
                  if (number % tree_every == 0 && !trees.empty())
                  {
                      draw_house(trees.front(), tree_windows, x, tree_height, number, inside,
                                 context.time);
                      return;
                  }
                  const std::size_t look =
                      static_cast<std::size_t>(number - number / tree_every) % house_windows.size();
                  if (look < houses.size())
                  {
                      draw_house(houses[look], house_windows[look], x, house_height, number, inside,
                                 context.time);
                  }
              });

    DrawPlane(Vector3{length, 0.005f, context.stage.z}, Vector2{finish_width, lane_step * 3.0f},
              lane_mark);
}

} // namespace ce::render::circus
