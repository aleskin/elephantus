#pragma once

namespace ce::core::circus
{

// All game numbers that are not decided yet, in one place. The game reads them from the
// game config assets/config.txt (settings/config); these defaults are used for
// missing keys and by the screenshot scripts, so the shots do not depend on the file.
struct Tunables
{
    // TODO(CEL-00031): walking speed on two legs, metres per second; tune with Polina.
    double walk_speed = 3.0;
    // TODO(CEL-00031): how high the salto jump lifts the elephant, metres.
    double jump_height = 1.3;
    // TODO(CEL-00031): how fast the elephant comes down, metres per second squared.
    double gravity = 20.0;
    // TODO(CEL-00010): "very fast" - the longest pause between X and B, seconds.
    double salto_window = 0.4;
    // TODO(CEL-00029): time without A and without a jump before the elephant falls, seconds.
    double fall_grace = 0.3;
    // Owner (2026-11-30): getting up onto the hind legs takes time before the walk.
    // TODO(CEL-00073): "at least half a second".
    double rise_time = 0.5;
    // TODO(CEL-00031): pause after a fall or a touched hoop before the level starts over.
    double restart_delay = 1.0;
    // Owner (2026-11-28): points for every salto, forward or backward, with or without a
    // hoop. TODO(CEL-00064): 5 from the earlier "5 for a jump".
    double salto_points = 5.0;
    // Owner (2026-11-29): the faster the elephant, the more points for a salto: this many
    // more for every speed-up on the level before the take-off. TODO(CEL-00072): 1 from
    // "not 5, but 6, 7".
    double speed_bonus = 1.0;
    // Owner (2026-12-01): a salto backward takes this many speed-ups off when the elephant
    // lands, never below the level's starting speed. TODO(CEL-00082): one.
    double backward_slowdown = 1.0;
    // Owner (2026-11-28): a salto through a hoop gives this many times the points.
    double hoop_multiplier = 2.0;
    // Owner (2026-12-29, CEL-00055): a jump gets over an obstacle when it starts neither too early
    // nor too late. How far from the exact middle of that time it may start, as a share of the way
    // to the edge: up to `perfect_share` - 3 points more, up to `good_share` - 2, farther - 1.
    double perfect_share = 0.1;
    double good_share = 0.5;
    // Owner (2026-11-27): attempts in one run; a fall or a touched hoop takes one.
    double attempts = 3.0;
    // Owner (2026-12-19, CEL-00128; 2026-12-21, CEL-00132): "Alle-op!" starts this many seconds
    // before the best take-off for the next place; "op" is at the very end of the 0.4 s recording,
    // right when the buttons have to be pressed.
    double call_lead = 0.45;
    // Owner (2026-12-21, CEL-00132): a cheer for a trick of the hero's own only if this many
    // seconds are left before the next "Alle-op!" - the voices must not pile up.
    double praise_room = 0.8;

    // Owner (2026-12-29, CEL-00027): the points of the street are for food.
    // TODO(CEL-00173): how many, and is a burger worth more than a banana.
    double food_points = 5.0;
    // TODO(CEL-00173): how long the step to the next lane takes, seconds.
    double lane_time = 0.35;
    // The fight on the street (CEL-00171). TODO(CEL-00173): how long the elephant cries after a
    // hit, and how long the clown takes to step to the next lane; seconds.
    double cry_time = 1.5;
    double clown_lane_time = 0.7;

    // Speed straight up at the start of a jump and the time in the air.
    double jump_speed() const;
    double air_time() const;
    // Time from the take-off until the jump comes down to `height` (0 - to the floor).
    double time_down_to(double height) const;
    // Points for a salto that flew through `hoops` hoops, taken off after `speed_ups`
    // speed-ups; whole points.
    int salto_score(int hoops, int speed_ups = 0) const;
    // 3, 2 or 1 for a jump `miss` away from the middle: 0 - exact, 1 - it just got over.
    int exactness(double miss) const;
    // At least one attempt.
    int attempt_count() const;
    // Whole speed-ups the salto backward takes off, not below zero.
    int backward_slowdown_steps() const;
};

} // namespace ce::core::circus
