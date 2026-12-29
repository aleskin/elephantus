#pragma once

#include "core/minigames/circus/objects/mice.hpp"
#include "core/minigames/circus/objects/podium.hpp"
#include "core/text/kv_file.hpp"

#include <vector>

namespace ce::core::circus
{

// One stage of the fight: where the clown's throws land and where the mice set off, in metres
// after the place the stage starts at.
struct ClownStage
{
    std::vector<double> throws;
    Mice mice;
    // The street: the mice run along the lane the elephant is on when they set off.
    bool mice_on_his_lane = false;
};

// Owner (2026-12-24, CEL-00138): the boss, a big angry clown. He walks `ahead` metres in front
// of the elephant and throws things to jump over; a thing is thrown when the elephant is `reach`
// metres from where it lands. The mice let past by the salto backward run on into his leg: a
// leg for every stage, after the last one he falls and the elephant jumps onto him as onto the
// podium. A mistake costs one of the `hearts` and the stage starts over (on the
// street only the mice bring it back, a throw that hits does not); no hearts left - the
// level starts over.
struct Clown
{
    static constexpr int default_hearts = 3;
    static constexpr double default_ahead = 8.0;
    static constexpr double default_reach = 6.0;
    // Owner (2026-12-26): the clown lying on the floor is big, and the elephant lands on his
    // belly - the podium is the top of the belly, just under the top of the 1.3 m jump. Nobody
    // runs into him, he is not a wall: the elephant stops at his shoes.
    static constexpr double lying_width = 1.6;
    static constexpr double lying_height = 1.2;
    // From the middle of the belly to the tips of his shoes.
    static constexpr double lying_feet = 1.3;

    int hearts = default_hearts;
    double ahead = default_ahead;
    double reach = default_reach;
    std::vector<ClownStage> stages;

    Podium lying_at(double x) const;
};

// [clown] section: hearts, ahead, reach.
Clown parse_clown(const KvSection& section);
// [stage] section: throws (numbers split by spaces, growing), mice (required), behind, gain; on the
// street also lane = elephant (the lane he is on then) or all.
ClownStage parse_clown_stage(const KvSection& section);

} // namespace ce::core::circus
