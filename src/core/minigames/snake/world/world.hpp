#pragma once

#include "core/input/input_frame.hpp"
#include "core/minigames/snake/level/level.hpp"
#include "core/minigames/snake/settings/tunables.hpp"
#include "core/minigames/snake/world/pair.hpp"

#include <cstddef>
#include <vector>

namespace ce::core::snake
{

// What happened during a step, for sound, interface and the game flow.
enum class EventKind
{
    TrickCall,      // "Alle-op!": time for the move at the next obstacle or the pedestal
    Joined,         // the parrot is on the snake's back
    MoveStarted,    // the second press of a move: `pose` - which one
    Landed,         // up, up is over: back on the floor (or on the pedestal)
    ObstaclePassed, // the pair is past an obstacle
    MoveDone,       // a move ended well: `obstacles` passed in it, `speed_ups` before it
    FreeTrick,      // a move of its own, past no obstacle: the ringmaster cheers (CEL-00129)
    Hit,            // `who` ran into something or the parrot fell off: the level starts over
    LevelFinished,
};

struct Event
{
    EventKind kind;
    Pose pose = Pose::Normal;
    Who who = Who::Nobody;
    int obstacles = 0;
    int speed_ups = 0;
};

// One level being played: the snake, the parrot, the obstacles and the rules from SPEC.md.
class World
{
public:
    explicit World(LevelData level, Tunables tunables = {});

    const LevelData& level() const;
    const Tunables& tunables() const;
    const Pair& pair() const;
    // The pair before the last step, to draw it between the steps.
    const Pair& previous_pair() const;
    double time() const;
    // Crawling speed now: the crawl speed plus the level's speed_up for every speed-up.
    double speed() const;
    // One for every obstacle passed on a level with a speed_up.
    int speed_ups() const;
    bool finished() const;
    bool failed() const;

    std::vector<Event> step(const InputFrame& input, double dt);
    // A step in which the world stands still: the pair is drawn where it is.
    void hold();
    void set_tunables(const Tunables& tunables);

private:
    void join(const InputFrame& input, double dt, std::vector<Event>& events);
    void check_a(const InputFrame& input, double dt, std::vector<Event>& events);
    void press(const InputFrame& input, std::vector<Event>& events);
    void start_move(Pose pose, std::vector<Event>& events);
    void pose_step(double dt);
    void end_move(std::vector<Event>& events);
    void check_obstacles(std::vector<Event>& events);
    void check_podium(std::vector<Event>& events);
    void hit(Who who, std::vector<Event>& events);
    void finish(std::vector<Event>& events);
    void call_tricks(std::vector<Event>& events);
    // When the move for place `i` should start: obstacles in order, then the pedestal.
    double take_off(std::size_t i) const;
    // A cheer for a free trick ends before the next "Alle-op!" (CEL-00132).
    bool room_for_praise() const;

    LevelData level_;
    Tunables tunables_;
    Pair pair_;
    Pair previous_pair_;
    std::size_t next_obstacle_ = 0;
    std::size_t next_call_ = 0; // the next obstacle (or, after them, the pedestal) to call
    int speed_ups_ = 0;
    int move_obstacles_ = 0; // obstacles passed in the move going on
    int move_speed_ups_ = 0; // speed-ups before the move going on
    double time_ = 0.0;
};

} // namespace ce::core::snake
