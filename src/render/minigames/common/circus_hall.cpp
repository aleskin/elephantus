#include "render/minigames/common/circus_hall.hpp"

#include "render/palette.hpp"

#include <raylib.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ce::render
{

namespace
{

// Polina's palette (art/style.md).
constexpr Color paper = palette::white;
constexpr Color tent_red = palette::red;
constexpr Color sand{240, 194, 122, 255};
constexpr Color yellow = palette::yellow;
constexpr Color wood_light{201, 140, 84, 255};
constexpr Color wood_dark{178, 118, 68, 255};
constexpr std::array<Color, 6> flags = {{
    palette::red,
    palette::yellow,
    palette::green,
    palette::blue,
    palette::pink,
    {138, 79, 194, 255},
}};

// Sizes for scale 1 (the elephant), metres.
constexpr float margin = 10.0f;
constexpr float floor_front_z = 11.0f;
constexpr float barrier_z = -4.0f;
constexpr float barrier_height = 0.6f;
constexpr float barrier_thickness = 0.3f;
constexpr float trim_height = 0.08f;
constexpr float star_step = 1.6f;
constexpr float star_radius = 0.17f;
constexpr int rows = 5;
constexpr float first_row_z = -4.7f;
constexpr float row_depth = 1.15f;
constexpr float first_row_top = 0.55f;
constexpr float row_rise = 0.8f;
constexpr float seat_step = 0.95f;
constexpr float spectator_height = 1.05f;
constexpr float spectator_back = 0.45f;
constexpr float hop_height = 0.05f;
// The spectators who jump up for an exact jump (CEL-00168): so many jumps in so many seconds,
// metres up. The first place is for one spectator, the others join in; each in a row of its own.
constexpr float cheer_time = 1.2f;
constexpr float cheer_jumps = 2.0f;
constexpr float cheer_height = 0.9f;
struct CheerPlace
{
    int row;
    float seats_ahead;
};
constexpr std::array<CheerPlace, 3> cheer_places = {{{1, 2.0f}, {0, 5.0f}, {2, 7.0f}}};
// Nobody there, or two people in one picture: the next seats are tried.
constexpr int cheer_search = 12;
constexpr float wall_gap = 0.6f;
constexpr float wall_height = 18.0f;
constexpr float stripe_width = 1.6f;
constexpr float garland_span = 6.0f;
constexpr float garland_sag = 0.6f;
constexpr float garland_above = 3.0f;
constexpr float flag_step = 0.6f;
constexpr float flag_width = 0.42f;
constexpr float flag_length = 0.5f;
// Objects farther than this from the camera's x are out of sight.
constexpr float visible_half_width = 24.0f;
constexpr unsigned empty_seat_percent = 8;
constexpr unsigned pair_percent = 18;
constexpr float wide_picture = 1.4f;
// A guest from another mini-game (CEL-00109) sits on so many seats of a thousand.
constexpr unsigned guest_permille = 12;

std::uint32_t mix(std::uint32_t value)
{
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    value ^= value >> 16;
    return value;
}

std::uint32_t seat_hash(int row, int seat)
{
    return mix(static_cast<std::uint32_t>(seat) * 7919U +
               static_cast<std::uint32_t>(row) * 104729U + 0x9e3779b9U);
}

Color shade(Color colour, int darker)
{
    const auto down = [darker](unsigned char c)
    { return static_cast<unsigned char>(std::max(0, c - darker)); };
    return Color{down(colour.r), down(colour.g), down(colour.b), colour.a};
}

void star(Vector3 centre, float radius, Color colour)
{
    constexpr int points = 5;
    constexpr float inner = 0.45f;
    std::array<Vector3, points * 2> corners{};
    for (int k = 0; k < points * 2; ++k)
    {
        const float angle = PI / 2.0f + static_cast<float>(k) * PI / points;
        const float r = (k % 2 == 0) ? radius : radius * inner;
        corners[k] = Vector3{centre.x + r * std::cos(angle), centre.y + r * std::sin(angle),
                             centre.z};
    }
    for (int k = 0; k < points * 2; ++k)
    {
        DrawTriangle3D(centre, corners[k], corners[(k + 1) % (points * 2)], colour);
    }
}

struct Range
{
    float from;
    float to;
};

void draw_wall(const HallView& view, Range seen, float wall_z)
{
    const float s = view.scale;
    const float stripe = stripe_width * s;
    const float height = wall_height * s;
    const int first = static_cast<int>(std::floor(seen.from / stripe));
    const int last = static_cast<int>(std::ceil(seen.to / stripe));
    for (int k = first; k <= last; ++k)
    {
        const Color colour = (k % 2 == 0) ? tent_red : paper;
        DrawCube(Vector3{(static_cast<float>(k) + 0.5f) * stripe, height / 2.0f, wall_z}, stripe,
                 height, 0.05f * s, colour);
    }

    // Garlands of felt flags between the tent poles.
    const float top = (first_row_top + row_rise * (rows - 1) + garland_above) * s;
    const float span = garland_span * s;
    const float z = wall_z + 0.1f * s;
    const int first_span = static_cast<int>(std::floor(seen.from / span));
    const int last_span = static_cast<int>(std::ceil(seen.to / span));
    for (int k = first_span; k <= last_span; ++k)
    {
        const float start = static_cast<float>(k) * span;
        const int count = static_cast<int>(garland_span / flag_step);
        for (int f = 0; f < count; ++f)
        {
            const float along = (static_cast<float>(f) + 0.5f) / static_cast<float>(count);
            const float x = start + along * span;
            const float y = top - garland_sag * s * 4.0f * along * (1.0f - along);
            const Color colour = flags[static_cast<std::size_t>(k * count + f) % flags.size()];
            const float half = flag_width * s / 2.0f;
            DrawTriangle3D(Vector3{x - half, y, z}, Vector3{x, y - flag_length * s, z},
                           Vector3{x + half, y, z}, colour);
        }
        DrawCube(Vector3{start, top / 2.0f + 1.0f * s, z}, 0.12f * s, top + 2.0f * s, 0.12f * s,
                 shade(wood_dark, 30));
    }
}

bool is_wide(const Texture2D& picture)
{
    return static_cast<float>(picture.width) > wide_picture * static_cast<float>(picture.height);
}

// A wide picture (two people) sits only on an even seat and takes the next one too.
const Texture2D* picked_for(Audience& audience, int row, int seat)
{
    const std::vector<Texture2D>& pictures = audience.people();
    const std::vector<Texture2D>& guests = audience.guests();
    const std::uint32_t hash = seat_hash(row, seat);
    if (pictures.empty() || hash % 100U < empty_seat_percent)
    {
        return nullptr;
    }
    const bool pair_here = seat % 2 == 0 && (hash / 7U) % 100U < pair_percent;
    if (!pair_here && !guests.empty() && (hash / 13U) % 1000U < guest_permille)
    {
        return &guests[(hash / 13000U) % guests.size()];
    }
    const std::size_t first_pick = (hash / 100U) % pictures.size();
    for (std::size_t k = 0; k < pictures.size(); ++k)
    {
        const Texture2D& picture = pictures[(first_pick + k) % pictures.size()];
        if (is_wide(picture) == pair_here)
        {
            return &picture;
        }
    }
    return &pictures[first_pick];
}

// Who sits here: nobody on an empty seat and on the second seat of a pair.
const Texture2D* spectator_at(Audience& audience, int row, int seat)
{
    if (seat % 2 != 0)
    {
        const Texture2D* left = picked_for(audience, row, seat - 1);
        if (left != nullptr && is_wide(*left))
        {
            return nullptr;
        }
    }
    return picked_for(audience, row, seat);
}

struct Seat
{
    int row = 0;
    int seat = 0;

    bool operator==(const Seat&) const = default;
};

// Who jumps up for the cheer: next to the elephant, each at a place of its own.
std::vector<Seat> cheering_seats(Audience& audience, const HallView& view)
{
    std::vector<Seat> seats;
    if (view.cheer.age >= cheer_time)
    {
        return seats;
    }
    const std::size_t count =
        std::min(cheer_places.size(), static_cast<std::size_t>(std::max(0, view.cheer.spectators)));
    for (std::size_t i = 0; i < count; ++i)
    {
        const int from = static_cast<int>(
            std::floor(view.cheer.x / (seat_step * view.scale) + cheer_places[i].seats_ahead));
        for (int k = 0; k < cheer_search; ++k)
        {
            const Seat seat{cheer_places[i].row, from + k};
            const Texture2D* one = spectator_at(audience, seat.row, seat.seat);
            if (one != nullptr && !is_wide(*one))
            {
                seats.push_back(seat);
                break;
            }
        }
    }
    return seats;
}

void draw_row(Audience& audience, const HallView& view, Range seen, int row,
              const std::vector<Seat>& cheering)
{
    const float s = view.scale;
    const float front_z = (first_row_z - row_depth * static_cast<float>(row)) * s;
    const float top = (first_row_top + row_rise * static_cast<float>(row)) * s;
    const float depth = row_depth * s;
    const float length = seen.to - seen.from;
    const Color wood = (row % 2 == 0) ? wood_light : wood_dark;
    DrawCube(Vector3{(seen.from + seen.to) / 2.0f, top / 2.0f, front_z - depth / 2.0f}, length, top,
             depth, shade(wood, row * 8));

    const float step = seat_step * s;
    const float z = front_z - spectator_back * s;
    const unsigned char light = static_cast<unsigned char>(255 - row * 16);
    const Color tint{light, light, light, 255};
    const int first = static_cast<int>(std::floor(seen.from / step));
    const int last = static_cast<int>(std::ceil(seen.to / step));
    for (int seat = first; seat <= last; ++seat)
    {
        const Texture2D* picture = spectator_at(audience, row, seat);
        if (picture == nullptr)
        {
            continue;
        }
        const bool wide = is_wide(*picture);
        const std::uint32_t hash = seat_hash(row, seat);
        const float jitter = (static_cast<float>(hash % 1000U) / 1000.0f - 0.5f) * 0.25f * s;
        const float x = (static_cast<float>(seat) + (wide ? 1.0f : 0.5f)) * step + jitter;
        const float phase = static_cast<float>(hash % 628U) / 100.0f;
        const bool cheers =
            std::find(cheering.begin(), cheering.end(), Seat{row, seat}) != cheering.end();
        const float hop =
            s *
            (cheers
                 ? cheer_height * std::abs(std::sin(view.cheer.age / cheer_time * cheer_jumps * PI))
                 : hop_height *
                       std::max(0.0f, std::sin(static_cast<float>(view.time) * 5.0f + phase)));
        draw_picture(*picture, Vector3{x, top - 0.05f * s + hop, z}, spectator_height * s, tint);
    }
}

void draw_front(const HallView& view, Range seen, float total_from, float total_to)
{
    const float s = view.scale;
    const float total = total_to - total_from;
    const float centre = (total_from + total_to) / 2.0f;
    const float back_z = (first_row_z + 0.05f) * s;
    DrawPlane(Vector3{centre, 0.0f, (floor_front_z * s + barrier_z * s) / 2.0f},
              Vector2{total, (floor_front_z - barrier_z) * s}, sand);
    DrawPlane(Vector3{centre, -0.005f, (barrier_z * s + back_z) / 2.0f},
              Vector2{total, (barrier_z * s - back_z)}, shade(sand, 40));

    const float height = barrier_height * s;
    const float thickness = barrier_thickness * s;
    DrawCube(Vector3{centre, height / 2.0f, barrier_z * s}, total, height, thickness, tent_red);
    DrawCube(Vector3{centre, height + trim_height * s / 2.0f, barrier_z * s}, total,
             trim_height * s, thickness * 1.2f, paper);
    const float step = star_step * s;
    const float face_z = barrier_z * s + thickness / 2.0f + 0.01f * s;
    for (float x = std::floor(seen.from / step) * step; x <= seen.to; x += step)
    {
        star(Vector3{x, height / 2.0f, face_z}, star_radius * s, yellow);
    }
}

} // namespace

Audience::Audience(const std::filesystem::path& assets,
                   const std::vector<core::Character>& guests)
    : people_(assets / "sprites" / "audience")
{
    for (const core::Character& guest : guests)
    {
        guest_sets_.push_back(
            std::make_unique<SpriteSet>(assets / "sprites" / guest.pictures, guest.seat));
    }
}

const std::vector<Texture2D>& Audience::people()
{
    return people_.textures();
}

const std::vector<Texture2D>& Audience::guests()
{
    if (!guests_loaded_)
    {
        guests_loaded_ = true;
        for (const std::unique_ptr<SpriteSet>& set : guest_sets_)
        {
            const std::vector<Texture2D>& pictures = set->textures();
            guests_.insert(guests_.end(), pictures.begin(), pictures.end());
        }
    }
    return guests_;
}

void draw_circus_hall(Audience& audience, const HallView& view)
{
    const float s = view.scale;
    const float total_from = view.from_x - margin * s;
    const float total_to = view.to_x + margin * s;
    const Range seen{std::max(total_from, view.focus_x - visible_half_width * s),
                     std::min(total_to, view.focus_x + visible_half_width * s)};
    const float wall_z =
        (first_row_z - row_depth * static_cast<float>(rows) - wall_gap) * s;

    draw_wall(view, seen, wall_z);
    const std::vector<Seat> cheering = cheering_seats(audience, view);
    for (int row = rows - 1; row >= 0; --row)
    {
        draw_row(audience, view, seen, row, cheering);
    }
    draw_front(view, seen, total_from, total_to);
}

} // namespace ce::render
