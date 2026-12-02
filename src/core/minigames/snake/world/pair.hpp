#pragma once

#include "core/minigames/snake/level/level.hpp"

namespace ce::core::snake
{

// Owner (2026-12-02): at the start the snake is coiled up and the parrot sits on its perch;
// A brings them together, holding A they crawl on.
enum class PairState
{
    Apart,    // the snake coiled, the parrot on the perch
    Joining,  // the parrot flies down onto the snake's back, the snake stretches out
    Together, // crawling while A is held
    Hit, // ran into an obstacle or the side of the pedestal, or let go of A: the level starts over
    Greeting, // up on the pedestal: the level is done
};

// What the pair does with Up and Down (owner, 2026-12-02). The first press changes the pose
// at once; the second, quickly after it, makes the move.
enum class Pose
{
    Normal,
    WingsOpen,   // up: the parrot opened its wings and rose a little
    Pressed,     // down: the snake pressed itself to the floor
    FlyTogether, // up, up: the parrot carries the snake over a low obstacle
    ParrotUp,    // up, down: the parrot flies up a bit alone, the snake presses down
    Ducked,      // down, down: the snake pressed down, the parrot sat low
    Hop,         // down, up: the parrot hops - and hits anything above
};

// Who ran into the obstacle: each one is sad in its own way (owner, 2026-12-02).
enum class Who
{
    Nobody,
    Snake,
    Parrot,
    Both,
};

// The pair on the path. x is the middle of the snake; y is how high the snake is above the
// floor (in the air, or up on the pedestal).
struct Pair
{
    static constexpr double snake_length = 1.0;
    static constexpr double parrot_width = 0.5;
    // TODO(CEL-00092): up, down - "the parrot flies up a little".
    static constexpr double parrot_hop = 0.1;

    double x = 0.0;
    double y = 0.0;
    // Extra height of the parrot in ParrotUp.
    double parrot_lift = 0.0;
    PairState state = PairState::Apart;
    Pose pose = Pose::Normal;
    double state_time = 0.0;
    double pose_time = 0.0;
    bool moving = false;
    Who hit = Who::Nobody;
    // How long A has been let go while crawling, seconds.
    double without_a = 0.0;
    // Let go of A: the parrot fell off the snake's back.
    bool fell_off = false;
};

// The heights the snake and the parrot take up in their pose.
Span snake_span(const Pair& pair);
Span parrot_span(const Pair& pair);

} // namespace ce::core::snake
