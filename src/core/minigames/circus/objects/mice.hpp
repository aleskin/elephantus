#pragma once

#include "core/text/kv_file.hpp"

#include <optional>

namespace ce::core::circus
{

// Owner (2026-12-24, CEL-00057): a pack of 3-5 mice runs at the elephant from behind and hits
// its legs. Only the salto backward lets them run under: the elephant stays in place, the mice
// do not. A salto forward is too slow - the elephant keeps going, and they catch it in the air.
// The pack sets off when the elephant walks past `x`, `behind` metres behind it, as fast as the
// elephant plus `gain`.
struct Mice
{
    // The pack along the path and how high it reaches: legs lower than that are hit.
    static constexpr double length = 2.4;
    static constexpr double height = 0.4;
    static constexpr double default_behind = 6.0;
    static constexpr double default_gain = 4.5;

    double x = 0.0;
    double behind = default_behind;
    double gain = default_gain;
    // The street (CEL-00170): the lane they run along; none - the whole width, there is no lane to
    // step to. In the circus always none.
    std::optional<int> lane = std::nullopt;
};

// [mice] section: x (required), behind, gain, lane = near | middle | far | all.
Mice parse_mice(const KvSection& section);

enum class PackState
{
    Waiting, // the elephant has not reached x yet
    Running, // after the elephant
    Gone,    // ran past it: off they go, faster and faster
    Fled,    // they caught the elephant in the fight: they run on too, but hit nobody
};

// One pack on its run.
struct MicePack
{
    Mice mice;
    PackState state = PackState::Waiting;
    double front = 0.0; // the nose of the first mouse
    double speed = 0.0;

    double back() const;
};

} // namespace ce::core::circus
