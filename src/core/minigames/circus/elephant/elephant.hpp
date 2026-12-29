#pragma once

#include <cmath>

namespace ce::core::circus
{

enum class ElephantState
{
    Standing, // at the start, on four legs, waiting for A
    Rising,   // A held: getting up onto the hind legs, not moving yet (CEL-00073);
              // A let go: going back down onto four legs (CEL-00087)
    Walking,  // on two legs while A is held
    Jumping,  // in the air, turning the salto
    Fallen,   // back on four legs: the level starts over
    Greeting, // the level is done: turns to the audience, bows and waves (CEL-00070)
};

// The elephant on the path.
struct Elephant
{
    // TODO(CEL-00018): body size of the grey block, until the elephant gets a shape.
    static constexpr double length = 1.6;
    static constexpr double height = 1.2;
    // TODO(CEL-00018): the elephant touches things as a ball of this radius (curled up
    // in the salto, its feet on the floor when walking).
    static constexpr double body_radius = 0.45;

    ElephantState state = ElephantState::Standing;
    double x = 0.0;  // middle of the body along the path
    double y = 0.0;  // bottom of the body above the floor
    double vy = 0.0; // speed up, metres per second
    double air_time = 0.0;
    double salto = 0.0;     // how much of the turn is done: 0 at the take-off, 1 at landing
    bool backward = false;  // the salto turns backward, onto the back (B then X)
    double without_a = 0.0; // seconds on the floor without A and without a jump
    double greeting = 0.0;  // seconds since the level was done, for the bow and the wave
    double rise = 0.0;      // how far up on the hind legs: 0 on four legs, 1 up

    // The street (CEL-00027): the lane it steps to and where between the lanes it is now, from
    // near_lane to far_lane; in the circus always the middle one.
    int lane = 0;
    double across = 0.0;

    bool on_two_legs() const
    {
        return state == ElephantState::Walking || state == ElephantState::Jumping;
    }
    double centre_y() const
    {
        return y + body_radius;
    }
};

// The elephant as drawn between two logic steps: `alpha` 0 is `previous`, 1 is `current`.
// A big leap (the level started over) is not smoothed: the elephant is just there.
inline Elephant blend(const Elephant& previous, const Elephant& current, double alpha)
{
    constexpr double max_leap = 1.0;
    Elephant shown = current;
    if (std::abs(current.x - previous.x) > max_leap)
    {
        return shown;
    }
    shown.x = previous.x + (current.x - previous.x) * alpha;
    shown.y = previous.y + (current.y - previous.y) * alpha;
    shown.across = previous.across + (current.across - previous.across) * alpha;
    if (previous.state == ElephantState::Jumping && current.state == ElephantState::Jumping)
    {
        shown.salto = previous.salto + (current.salto - previous.salto) * alpha;
    }
    if (previous.state == ElephantState::Rising && current.state == ElephantState::Rising)
    {
        shown.rise = previous.rise + (current.rise - previous.rise) * alpha;
    }
    return shown;
}

} // namespace ce::core::circus
