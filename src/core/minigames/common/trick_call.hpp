#pragma once

#include <cstddef>

namespace ce::core
{

// Owner (2026-12-19, CEL-00128): the ringmaster says "Alle-op!" when it is time for a trick:
// the call starts `lead` seconds before the hero reaches the place where the trick should
// start (`take_off`), so that "op" sounds right when the button has to be pressed. Each
// mini-game knows its places (obstacles, then the podium) and where the trick for each one
// starts; this decides when to call the next one. The call does not wait for the hero to be
// free: on a fast level the take-off for the next object comes soon after landing, and only a
// call started in the air still says "op" in time.
enum class TrickCall
{
    Wait,   // too early
    Now,    // call it
    Missed, // the hero is past the take-off without a call: no call for this place
};

// `x` - where the hero is, `speed` - how fast it goes now.
inline TrickCall check_trick_call(double x, double speed, double take_off, double lead)
{
    if (x > take_off)
    {
        return TrickCall::Missed;
    }
    if (x + speed * lead < take_off)
    {
        return TrickCall::Wait;
    }
    return TrickCall::Now;
}

// How many calls are due this step. `next` is the first of `places` not called yet and moves on;
// `take_off(i)` - where the trick for place i starts.
template <typename TakeOff>
int calls_due(std::size_t& next, std::size_t places, double x, double speed, double lead,
              TakeOff take_off)
{
    int calls = 0;
    for (; next < places; ++next)
    {
        const TrickCall call = check_trick_call(x, speed, take_off(next), lead);
        if (call == TrickCall::Wait)
        {
            break;
        }
        calls += call == TrickCall::Now ? 1 : 0;
    }
    return calls;
}

// Owner (2026-12-21, CEL-00132): the ringmaster's voices must not pile up. A cheer of
// `room` seconds fits only if it ends before the next call starts.
inline bool room_before_call(double x, double speed, double take_off, double lead, double room)
{
    if (x > take_off || speed <= 0.0)
    {
        return true;
    }
    return (take_off - x) / speed - lead >= room;
}

} // namespace ce::core
