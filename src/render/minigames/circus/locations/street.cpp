#include "render/minigames/circus/lanes.hpp"
#include "render/minigames/circus/locations/location.hpp"
#include "render/minigames/common/felt.hpp"
#include "render/minigames/common/shout_bubble.hpp"
#include "render/palette.hpp"
#include "render/soft_shapes.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string_view>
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

// Owner (2026-12-29, CEL-00178): who cheers for an exact jump shouts, two from the windows and the
// third out of a bush, from behind a corner or from a tree: a bird. The game is international: the
// words are the same in every language.
constexpr std::array<std::string_view, 3> shout_words = {"WOW!", "OHO!", "SUPER!"};
constexpr std::array<Color, 3> shout_colours = {
    {{255, 236, 110, 255}, {255, 255, 255, 255}, {255, 190, 205, 255}}};
constexpr float shout_delay = 0.12f; // each a little later than the one before
constexpr std::size_t shouts_from_windows = 2;
constexpr float shout_empty_farther =
    4.0f; // a window where nobody lives counts as this much farther
// The windows this far behind and ahead of the elephant; the nearest to a little ahead first.
constexpr float shout_behind = 2.0f;
constexpr float shout_far = 6.0f;
constexpr float shout_ahead = 1.5f;
// Outside nobody shouts right by the elephant, it would soon hide them, nor from behind the clown.
constexpr float shout_outside_near = 2.2f;
constexpr float shout_outside_far = 6.0f;
constexpr float shout_apart = 1.5f; // from one who shouts outside to the others

// Owner (2026-12-29): bushes and trees are on the street too: between the houses now a bush, blue
// as on the drawing of the tree with windows, now a tree with a bird - Polina's parrot.
constexpr Color bush_colour{88, 104, 200, 255};
constexpr Color bush_light{112, 132, 222, 255};
constexpr float bush_z = houses_z + 0.5f;
constexpr Color trunk_colour{120, 72, 44, 255};
constexpr Color crown_colour{88, 160, 72, 255};
constexpr Color crown_light{124, 190, 88, 255};
constexpr float green_tree_z = houses_z - 0.6f;
constexpr float bird_height = 0.75f;
// Where it sits on the tree, from the foot of the tree.
constexpr Vector3 bird_branch{0.3f, 2.55f, 0.75f};
enum BirdPicture : std::size_t
{
    BirdSits,
    BirdWingsUp,
    BirdPictures,
};
constexpr float bush_person_z = houses_z + 0.1f;
constexpr float person_height = 0.95f;
constexpr float bush_person_up = 0.62f; // the chin over the leaves
constexpr float jump_out_time = 0.2f;
constexpr float corner_z = houses_z - 0.05f; // behind the house
constexpr float house_side = 0.47f;          // the wall from the middle, in shares of the picture
constexpr float corner_out = 0.38f;          // the middle of the head from the wall, metres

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

float width_of(const Texture2D& picture, float height)
{
    return height * static_cast<float>(picture.width) / static_cast<float>(picture.height);
}

Vector3 middle_of(const Rectangle& glass, const Texture2D& picture, float x, float height)
{
    return {x + (glass.x + glass.width / 2.0f - 0.5f) * width_of(picture, height),
            (1.0f - glass.y - glass.height / 2.0f) * height, houses_z + 0.02f};
}

// Every other house and every other tree, whatever the colour.
bool is_inhabited(int number)
{
    return (number + number / tree_every) % 2 == 0;
}

struct House
{
    int number; // from 0 whatever side of the start it is on
    float x;
    float height;
    const Texture2D& picture;
    const Windows& windows;
};

template <typename Draw> void each_house(Props& props, Range seen, const Draw& draw)
{
    const std::vector<Texture2D>& houses = props.house.textures();
    const std::vector<Texture2D>& trees = props.tree_house.textures();
    each_seen(seen, house_step,
              [&](int i, float x)
              {
                  const int number = i + 1000;
                  if (number % tree_every == 0 && !trees.empty())
                  {
                      draw(House{number, x, tree_height, trees.front(), tree_windows});
                      return;
                  }
                  const std::size_t look =
                      static_cast<std::size_t>(number - number / tree_every) % house_windows.size();
                  if (look < houses.size())
                  {
                      draw(House{number, x, house_height, houses[look], house_windows[look]});
                  }
              });
}

void draw_bush(int number, float x)
{
    const float big = 0.9f + 0.1f * static_cast<float>(hash_of(number) % 3U);
    soft_sphere(Vector3{x - 0.48f * big, 0.27f * big, bush_z}, 0.36f * big, bush_colour);
    soft_sphere(Vector3{x + 0.5f * big, 0.25f * big, bush_z}, 0.34f * big, bush_colour);
    soft_sphere(Vector3{x + 0.2f * big, 0.45f * big, bush_z - 0.05f}, 0.36f * big, bush_light);
    soft_sphere(Vector3{x - 0.18f * big, 0.4f * big, bush_z + 0.05f}, 0.4f * big, bush_light);
}

// Between the house `number` and the next one: a tree or a bush.
bool is_tree_gap(int number)
{
    return number % 2 == 0;
}

float gap_x(int number)
{
    return (static_cast<float>(number) + 0.5f) * house_step;
}

float tree_size(int number)
{
    return 0.9f + 0.1f * static_cast<float>(hash_of(number + 7) % 3U);
}

Vector3 bird_feet(int number)
{
    const float big = tree_size(number);
    return {gap_x(number) + bird_branch.x * big, bird_branch.y * big, green_tree_z + bird_branch.z};
}

void draw_green_tree(int number, float x)
{
    const float big = tree_size(number);
    const float z = green_tree_z;
    soft_cylinder(Vector3{x, 0.0f, z}, Vector3{x, 1.9f * big, z}, 0.17f, 0.12f, trunk_colour, 12);
    soft_sphere(Vector3{x - 0.42f * big, 2.1f * big, z}, 0.55f * big, crown_colour);
    soft_sphere(Vector3{x + 0.42f * big, 2.15f * big, z}, 0.52f * big, crown_colour);
    soft_sphere(Vector3{x, 2.65f * big, z + 0.05f}, 0.62f * big, crown_light);
}

enum class Hideout
{
    Window,
    Bush,
    Corner,
    Tree,
};

// Somebody who shouts for the jump.
struct Shout
{
    Hideout from;
    int number; // of the house or of the place between two houses
    Vector3 mouth;
    float side;       // of the house: -1 left, 1 right; 0 - between two houses
    std::size_t window = 0;
    float age = 0.0f; // seconds since it began, below zero - not yet
};

// As many as cheer: two windows, then outside - a bush, a corner or a bird - and windows again when
// there is nobody near outside. Out of a window where nobody lives somebody looks only to shout.
std::vector<Shout> shouts_of(Props& props, const HallCheer& cheer)
{
    std::vector<Shout> shouts;
    std::vector<Shout> windows;
    const auto count = static_cast<std::size_t>(std::max(0, cheer.spectators));
    if (count == 0 || cheer.age >= shout_time + shout_delay * static_cast<float>(count))
    {
        return shouts;
    }
    const float x = cheer.x + shout_ahead;
    const auto way = [x](const Shout& shout)
    {
        const bool empty = shout.from == Hideout::Window && !is_inhabited(shout.number);
        return std::abs(shout.mouth.x - x) + (empty ? shout_empty_farther : 0.0f);
    };
    const Range near{cheer.x - shout_behind, cheer.x + shout_far};
    std::vector<Shout> outside;
    each_house(props, near,
               [&](const House& house)
               {
                   for (std::size_t i = 0; i < house.windows.size(); ++i)
                   {
                       const Rectangle& glass = house.windows[i];
                       const Vector3 middle =
                           middle_of(glass, house.picture, house.x, house.height);
                       const float off = middle.x - house.x;
                       // Not the middle one of a tree: its neighbours would be shouted over.
                       if (glass.width > 0.0f && std::abs(off) > 0.45f && middle.x >= near.from &&
                           middle.x <= near.to)
                       {
                           windows.push_back(Shout{Hideout::Window, house.number, middle,
                                                   std::copysign(1.0f, off), i});
                       }
                   }
                   // The trunk of the tree with windows hides nobody.
                   for (const float side : {-1.0f, 1.0f})
                   {
                       const float wall = house_side * width_of(house.picture, house.height);
                       const Vector3 mouth{house.x + side * (wall + corner_out),
                                           0.4f * person_height, corner_z};
                       // A bush would hide who stands at the corner.
                       const int gap = side > 0.0f ? house.number : house.number - 1;
                       if (&house.windows != &tree_windows && is_tree_gap(gap))
                       {
                           outside.push_back(Shout{Hideout::Corner, house.number, mouth, side});
                       }
                   }
               });
    std::ranges::sort(windows, {}, way);
    const auto later =
        windows.begin() +
        static_cast<std::ptrdiff_t>(std::min({windows.size(), count, shouts_from_windows}));
    shouts.assign(windows.begin(), later);

    const int gap = static_cast<int>(std::floor(x / house_step));
    for (const int number : {gap - 1, gap, gap + 1, gap + 2})
    {
        if (is_tree_gap(number))
        {
            Vector3 beak = bird_feet(number);
            beak.y += bird_height * 0.7f;
            if (props.parrot.textures().size() >= BirdPictures)
            {
                outside.push_back(Shout{Hideout::Tree, number, beak, 1.0f});
            }
            continue;
        }
        const Vector3 mouth{gap_x(number), bush_person_up + 0.4f * person_height, bush_person_z};
        outside.push_back(Shout{Hideout::Bush, number, mouth, 0.0f});
    }
    std::ranges::sort(outside, {}, way);
    for (const Shout& one : outside)
    {
        const bool crowded =
            std::ranges::any_of(shouts,
                                [&](const Shout& other)
                                {
                                    return std::abs(other.mouth.x - one.mouth.x) < shout_apart;
                                });
        const bool seen =
            one.mouth.x > cheer.x + shout_outside_near && one.mouth.x < cheer.x + shout_outside_far;
        if (shouts.size() < count && !crowded && seen)
        {
            shouts.push_back(one);
        }
    }
    for (auto one = later; one != windows.end() && shouts.size() < count; ++one)
    {
        shouts.push_back(*one);
    }
    for (std::size_t i = 0; i < shouts.size(); ++i)
    {
        shouts[i].age = cheer.age - shout_delay * static_cast<float>(i);
    }
    return shouts;
}

// 0 - hidden, 1 - all out: jumps out, shouts and hides again.
float out_of_hideout(float age)
{
    return std::clamp(std::min(age, shout_time - age) / jump_out_time, 0.0f, 1.0f);
}

void draw_house(const House& house, const std::vector<const Texture2D*>& people,
                const std::vector<Shout>& shouts, double time)
{
    draw_picture(house.picture, Vector3{house.x, 0.0f, houses_z}, house.height, WHITE);
    if (people.empty())
    {
        return;
    }
    const float width = width_of(house.picture, house.height);
    for (std::size_t i = 0; i < house.windows.size(); ++i)
    {
        const Rectangle& glass = house.windows[i];
        const auto shout = std::ranges::find_if(shouts,
                                                [&](const Shout& one)
                                                {
                                                    return one.from == Hideout::Window &&
                                                           one.number == house.number &&
                                                           one.window == i && one.age > 0.0f &&
                                                           one.age < shout_time;
                                                });
        const bool lives = is_inhabited(house.number);
        if (glass.width <= 0.0f || (!lives && shout == shouts.end()))
        {
            continue;
        }
        const float phase = static_cast<float>(house.number) + 2.0f * static_cast<float>(i);
        float peek =
            peek_share * (0.5f + 0.5f * std::sin(static_cast<float>(time) * peek_speed + phase));
        if (!lives)
        {
            // Up from behind the sill and down again.
            peek = std::max(peek, 0.9f * (1.0f - out_of_hideout(shout->age)));
        }
        // Neighbours differ: the next window takes the next person.
        const std::size_t who = static_cast<std::size_t>(house.number * 3) + i;
        draw_face(*people[who % people.size()],
                  middle_of(glass, house.picture, house.x, house.height),
                  Vector2{glass.width * width, glass.height * house.height}, peek);
    }
}

// Sits on its tree and waves its wings while it shouts.
void draw_bird(Props& props, int number, const std::vector<Shout>& shouts)
{
    const std::vector<Texture2D>& pictures = props.parrot.textures();
    if (pictures.size() < BirdPictures)
    {
        return;
    }
    const bool shouting = std::ranges::any_of(shouts,
                                              [number](const Shout& shout)
                                              {
                                                  return shout.from == Hideout::Tree &&
                                                         shout.number == number &&
                                                         shout.age > 0.0f && shout.age < shout_time;
                                              });
    const Texture2D& sits = pictures[BirdSits];
    const Texture2D& picture = shouting ? pictures[BirdWingsUp] : sits;
    // The same bird in both pictures: as many metres to a pixel.
    const float height =
        bird_height * static_cast<float>(picture.height) / static_cast<float>(sits.height);
    draw_picture(picture, bird_feet(number), height, WHITE);
}

// Jumps up out of the bush or looks out from behind the corner, shouts and hides again.
void draw_person_outside(const Shout& shout, const std::vector<const Texture2D*>& people)
{
    if (people.empty() || shout.age <= 0.0f || shout.age >= shout_time)
    {
        return;
    }
    const float hidden = (1.0f - out_of_hideout(shout.age)) * person_height;
    const Vector3 feet = shout.from == Hideout::Bush
                             ? Vector3{shout.mouth.x, bush_person_up - hidden, shout.mouth.z}
                             : Vector3{shout.mouth.x - shout.side * hidden, 0.0f, shout.mouth.z};
    const std::size_t who = hash_of(shout.number) % people.size();
    draw_picture(*people[who], feet, person_height, WHITE);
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
    const std::vector<const Texture2D*> people = single_people(props.audience);
    const std::vector<Shout> shouts = shouts_of(props, context.cheer);
    {
        const FeltCloth felt(props.felt);
        each_seen(seen, house_step,
                  [](int i, float)
                  {
                      if (is_tree_gap(i))
                      {
                          draw_green_tree(i, gap_x(i));
                      }
                      else
                      {
                          draw_bush(i, gap_x(i));
                      }
                  });
    }
    // Before the houses: a corner hides who stands behind it.
    each_seen(seen, house_step,
              [&](int i, float)
              {
                  if (is_tree_gap(i))
                  {
                      draw_bird(props, i, shouts);
                  }
              });
    for (const Shout& shout : shouts)
    {
        if (shout.from == Hideout::Corner)
        {
            draw_person_outside(shout, people);
        }
    }
    each_house(props, seen,
               [&](const House& house)
               {
                   draw_house(house, people, shouts, context.time);
               });
    for (const Shout& shout : shouts)
    {
        if (shout.from == Hideout::Bush)
        {
            draw_person_outside(shout, people);
        }
    }

    DrawPlane(Vector3{length, 0.005f, context.stage.z}, Vector2{finish_width, lane_step * 3.0f},
              lane_mark);
}

void draw_street_shouts(const PlaceContext& context, const Camera3D& camera)
{
    const std::vector<Shout> shouts = shouts_of(context.props, context.cheer);
    // Not the same word first every time.
    const std::size_t first = hash_of(static_cast<int>(context.cheer.x)) % shout_words.size();
    Camera3D at_jump = camera;
    at_jump.position.x += context.cheer.x - context.focus_x;
    at_jump.target.x += context.cheer.x - context.focus_x;
    std::vector<ShoutBubble> bubbles;
    for (std::size_t i = 0; i < shouts.size(); ++i)
    {
        const std::size_t which = (first + i) % shout_words.size();
        bubbles.push_back(ShoutBubble{
            shout_words[which], shout_colours[which], GetWorldToScreen(shouts[i].mouth, camera),
            GetWorldToScreen(shouts[i].mouth, at_jump), shouts[i].side, shouts[i].age});
    }
    draw_shouts(bubbles);
}

} // namespace ce::render::circus
