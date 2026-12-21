#pragma once

namespace ce::core::snake
{

// All snake and parrot numbers that are not decided yet, in one place. The game reads them
// from the game config assets/config.txt (settings/config); these defaults are used for
// missing keys and by the screenshot scripts.
struct Tunables
{
    // TODO(CEL-00092): how fast the pair crawls while A is held, metres per second.
    double crawl_speed = 3.0;
    // Owner (2026-12-02): after A the parrot flies down onto the snake's back and the snake
    // stretches out; TODO(CEL-00092): how long that takes, seconds.
    double join_time = 0.8;
    // Owner (2026-12-02): let go of A while crawling - the parrot falls off, like the
    // elephant. How long A may be let go before that, seconds (the elephant's fall_grace).
    double fall_grace = 0.3;
    // TODO(CEL-00092): "quickly, like the salto" - the longest pause between the two
    // presses of a move, seconds.
    double combo_window = 0.4;
    // TODO(CEL-00092): how long the parrot stays up (up, down) or the pair stays low
    // (down, down), seconds.
    double move_time = 0.9;
    // TODO(CEL-00092): up, up - how long the parrot carries the snake, seconds.
    double fly_time = 1.0;
    // TODO(CEL-00092): up, up - how high it carries the snake, metres.
    double fly_height = 1.5;
    // Pause after a hit before the level starts over, seconds.
    double restart_delay = 1.0;
    // Owner (2026-12-02): points like the elephant's. TODO(CEL-00092): 5 for every move
    // done (up-up, up-down, down-down), like a salto.
    double move_points = 5.0;
    // More points for every speed-up on the level before the move, like the elephant's.
    double speed_bonus = 1.0;
    // A move that passes an obstacle gives this many times the points.
    double obstacle_multiplier = 2.0;
    // Attempts in one run; a hit takes one.
    double attempts = 3.0;
    // Owner (2026-12-19, CEL-00128; 2026-12-21, CEL-00132): "Alle-op!" starts this many seconds
    // before the best take-off for the next place; "op" is at the very end of the 0.4 s recording,
    // right when the buttons have to be pressed.
    double call_lead = 0.45;
    // Owner (2026-12-21, CEL-00132): a cheer for a trick of the hero's own only if this many
    // seconds are left before the next "Alle-op!" - the voices must not pile up.
    double praise_room = 0.8;

    // Points for a move that passed `obstacles` obstacles, started after `speed_ups`
    // speed-ups; whole points.
    int move_score(int obstacles, int speed_ups = 0) const;
    // At least one attempt.
    int attempt_count() const;
};

} // namespace ce::core::snake
