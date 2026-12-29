#pragma once

#include "core/minigames/common/campaign.hpp"
#include "core/text/kv_file.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace ce::core::snake
{

// Owner (2026-12-02): obstacles low (a box, a ring: fly over - up, up), in the middle (a
// bar: the parrot goes up, the snake presses down - up, down) and high (duck - down, down).
enum class Place
{
    Low,
    Middle,
    Top,
};

// How an obstacle looks; the rule stays the one of its place.
enum class Look
{
    Plain,
    // Polina (2026-12-13): the magic witch feather floats high - duck under it (down, down).
    // Only for place = top, at most one per level (CEL-00110).
    Feather,
    // Owner (2026-12-17): the elephant's ring on its pole - up, up and fly through it. Only for
    // place = low; not on the training level.
    Ring,
};

// Up the height of the side view, metres.
struct Span
{
    double bottom = 0.0;
    double top = 0.0;
};

bool overlaps(Span a, Span b);

// TODO(CEL-00092): how the obstacles look and how big they are is Polina's call; the sizes
// are picked so that every obstacle is passed by exactly one move.
struct Obstacle
{
    static constexpr double low_width = 0.8;
    static constexpr double low_height = 0.7;
    static constexpr double bar_width = 0.3;
    static constexpr Span bar{0.35, 0.6};
    // Above the bar the gate is closed at this height, so the pair cannot fly over it.
    static constexpr double gate_top = 1.4;
    static constexpr double top_width = 0.8;
    static constexpr double top_bottom = 0.65;
    // The ring: its inside starts where a low obstacle ends and is above the highest flight.
    static constexpr double ring_centre = 1.55;
    static constexpr double ring_radius = 0.85;
    // How high the solid parts go: above the jumps.
    static constexpr double ceiling = 3.0;

    Place place = Place::Low;
    double x = 0.0; // middle of the obstacle along the path
    Look look = Look::Plain;

    double width() const;
    double left() const;
    double right() const;
    // Is anything from `body` (bottom to top) inside the solid parts of the obstacle?
    bool blocks(Span body) const;
};

// The finish: a pedestal to jump onto (owner, 2026-12-02).
// TODO(CEL-00092): how to get onto it and how big it is - Polina decides.
struct Podium
{
    static constexpr double default_width = 2.0;
    static constexpr double default_height = 0.6;

    double x = 0.0;
    double width = default_width;
    double height = default_height;

    double left() const;
    double right() const;
};

// One level: what stands on the path from x = 0 to x = length.
struct LevelData
{
    std::string title;
    std::string music; // assets/sounds/music/<music>.ogg, empty - silence
    double length = 0.0;
    double start_x = 0.0;
    // How much faster the pair crawls after every obstacle passed, metres per second.
    double speed_up = 0.0;
    std::vector<Obstacle> obstacles; // sorted by x
    std::optional<Podium> podium;
};

// Level file: one [level] section (title, music, length, start, speed_up), one [obstacle] section
// per obstacle (place = low | middle | top, x, look = feather for one top obstacle, look = ring
// for low ones) and at most one [podium] (x, width, height).
LevelData parse_level(const KvDocument& document);
LevelData load_level(const std::filesystem::path& path);

using ce::core::Campaign;
using ce::core::load_campaign;
using ce::core::parse_campaign;

} // namespace ce::core::snake
