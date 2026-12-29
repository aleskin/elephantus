#pragma once

#include "core/input/combo.hpp"
#include "core/input/input_frame.hpp"
#include "core/minigames/circus/elephant/elephant.hpp"
#include "core/minigames/circus/level/level.hpp"
#include "core/minigames/circus/objects/hoop.hpp"
#include "core/minigames/circus/objects/mice.hpp"
#include "core/minigames/circus/objects/podium.hpp"
#include "core/minigames/circus/settings/tunables.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace ce::core::circus
{

// What happened during a step. Sound, interface and the game flow react to events;
// the world itself knows nothing about them.
enum class EventKind
{
    TrickCall, // "Alle-op!": time to start the salto for the next hoop or the podium
    Jumped,
    Landed,
    HoopPassed,
    SaltoDone,   // landed on the feet after a salto; `hoops` - how many hoops and packs of
                 // mice it got over, `speed_ups` - how many times the level sped up before
                 // the take-off, `exactness` - how exact the jump over them was
    FreeTrick,   // a salto of its own, over nothing and not onto the podium: the ringmaster
                 // cheers (CEL-00129)
    HoopTouched, // the level starts over; in the fight a heart
    Fell,        // back on four legs: the level starts over
    PodiumHit,   // ran into the side of the podium: the level starts over
    MiceRun,     // a pack of mice sets off after the elephant: "pee-pee-pee" (CEL-00057)
    MicePassed,  // the pack ran under the salto backward
    MiceHit,     // the mice hit the legs: the level starts over; on the street a fright, in its
                 // fight a heart
    // The fight with the clown (CEL-00138):
    ClownThrow, // he throws the next thing to jump over
    ClownHit,   // the mice ran into his leg: the next stage
    ClownFell,  // the last leg: he lies down, the podium to land on
    HeartLost,  // a mistake in the fight: minus a heart; in the circus A gets the elephant up,
                // on the street it walks on
    LevelFinished,
    FoodEaten, // on the street (CEL-00027)
};

struct Event
{
    EventKind kind;
    int hoops = 0;
    int speed_ups = 0;
    // 3 - right in the middle of the good time, 2, 1; 0 - over no hoop (CEL-00055).
    int exactness = 0;
};

// Does a ball touch a hoop standing across the path? In the side view only the opening
// of the ring is free: everything from the floor up to the bottom of the ring counts as
// solid, so the elephant cannot walk under it, and so does the top of the ring.
// TODO(CEL-00030): through the ring for now; over it, if Polina says so.
bool touches_hoop(const Hoop& hoop, double x, double centre_y, double radius);

// A jump whose top is this far before or after the hoop, metres along the path, still just gets
// over it; `speed` - along the path.
double jump_reach(const Hoop& hoop, const Tunables& tunables, double speed);

// The fight with the clown going on (CEL-00138).
struct ClownFight
{
    std::size_t stage = 0;
    int hearts = 0;
    int legs = 0;            // legs hit by the mice
    double x = 0.0;          // where the clown is
    bool down = false;       // fallen after the last leg: the podium
    int stage_speed_ups = 0; // the speed the stage starts with, again after a lost heart
    std::size_t first_throw = 0; // where the throws of the stage start in hoops()
    std::size_t thrown = 0;      // throws of the stage made so far
    std::size_t on_floor = 0;    // hoops() before this one landed while the elephant was down
    double down_for = 0.0;       // how long it has been down after a lost heart
    // The street (CEL-00171): he is as wide as two lanes and keeps to the elephant's, but not while
    // the mice run.
    double side = 0.5;   // the middle of his two lanes: 0.5 - the far ones, -0.5 - the near ones
    double across = 0.5; // where he is now, on the way there
};

// What the elephant ran into on the street: it flies off the path.
struct Knocked
{
    Hoop hoop;
    double age = 0.0; // seconds since then
};

// Spectators who jump up for an exact jump (owner, 2026-12-29, CEL-00168): as many as the points
// it brought.
struct Cheer
{
    int spectators = 0;
    double x = 0.0;   // where the elephant landed
    double age = 0.0; // seconds since then
};

// Food of the street and whether the elephant has had it.
struct Snack
{
    Food food;
    bool eaten = false;
};

// One level being played: the elephant, the objects and the rules from SPEC.md.
class World
{
public:
    explicit World(LevelData level, Tunables tunables = {});

    const LevelData& level() const;
    const Tunables& tunables() const;
    const Elephant& elephant() const;
    // The elephant before the last step, to draw it between the steps (CEL-00069).
    const Elephant& previous_elephant() const;
    double time() const;
    // The packs of mice of the level, in the order of their x (CEL-00057).
    const std::vector<MicePack>& mice() const;
    // Hoops on the path now: the level's, or the ones the clown threw, sorted by x.
    const std::vector<Hoop>& hoops() const;
    // The food of the street, sorted by x (CEL-00027).
    const std::vector<Snack>& snacks() const;
    // The podium now: the level's, or the clown lying on the floor.
    const std::optional<Podium>& podium() const;
    // The fight, on a level with [clown].
    const std::optional<ClownFight>& fight() const;
    // For the last exact jump; no spectators before the first one.
    const Cheer& cheer() const;
    // Walking speed now: the walk speed plus the level's speed_up for every speed-up.
    double speed() const;
    // How many times the level has sped up so far (CEL-00072): one for every hoop passed,
    // minus the slowdowns of the saltos backward (CEL-00082).
    int speed_ups() const;
    bool finished() const;
    // The elephant is down and the level starts over. In the fight only once the hearts are
    // out: before that A gets it up and the fight goes on from the same place.
    bool failed() const;

    // Caught by the mice of the street, still on four legs: A has to be pressed anew.
    bool frightened() const;
    // Owner (2026-12-29, CEL-00171): hit in the fight on the street, the elephant cries for a while
    // and walks on.
    bool crying() const;
    // The last thing it ran into there.
    const std::optional<Knocked>& knocked() const;

    std::vector<Event> step(const InputFrame& input, double dt);
    // A step in which the world stands still (the level is over): the elephant is drawn
    // where it is, not between two steps.
    void hold();
    // New numbers from the game config; the elephant keeps its place and state.
    void set_tunables(const Tunables& tunables);

private:
    // A jump that comes down on the belly of the clown lying on the floor.
    struct Leap
    {
        double speed = 0.0; // along the path
        double time = 0.0;  // until the landing
    };

    void rise(bool a_held, double dt);
    void walk(bool jump, bool backward, bool a_held, double dt, std::vector<Event>& events);
    void fly(double dt, std::vector<Event>& events);
    // Owner (2026-12-26, CEL-00153): the clown is down - any salto forward ends right on his
    // belly, the farther from him the higher and longer.
    void leap_onto_clown();
    // Owner (2026-12-26, CEL-00155): the elephant walks up to his shoes and waits there for the
    // jump, however long it takes.
    bool clown_waits() const;
    double stop_at_clown() const;
    void check_hoops(std::vector<Event>& events);
    // 3, 2 or 1 for the jump going on, just past `hoop`.
    int exactness_over(const Hoop& hoop) const;
    void check_podium(std::vector<Event>& events);
    void run_mice(double dt, std::vector<Event>& events);
    void run_away(double dt);
    // The mice of the street caught the elephant: nothing is lost, it only gets a fright and is
    // on four legs until A is pressed again. TODO(CEL-00173): ask Polina.
    void get_a_fright(std::vector<Event>& events);
    // Up - a lane farther, Down - a lane nearer; in a jump too.
    void change_lane(const InputFrame& input);
    void step_over(double dt);
    // A salto backward takes speed-ups off (CEL-00082).
    void slow_down();
    void eat(std::vector<Event>& events);
    // The things the clown throws at the lanes of the street: step to another lane or jump over.
    void dodge(std::vector<Event>& events);
    // Minus a heart, and the elephant walks on; it is down only without hearts.
    void hurt(EventKind why, std::vector<Event>& events);
    // The clown of the street keeps to the elephant's lane, but not when the mice are after his
    // leg.
    void turn_clown(double dt);
    void run_clown(std::vector<Event>& events);
    // The throws and the mice of the stage from where the elephant is, all of them to do; what
    // lies on the floor stays. `reused` - lands as the first throw what lies ahead already.
    void start_stage();
    void lay_out_stage(double from, std::optional<Hoop> reused);
    void drop_far_hoops();
    // Owner (2026-12-26, CEL-00150): after a lost heart the screen stays as it is; A gets the
    // elephant up, and it has to do all the throws of the stage again before the mice.
    void get_up();
    // The shortest way to an obstacle that still leaves time for "Alle-op!" and the jump.
    double run_up() const;
    bool fallen() const;
    void finish(std::vector<Event>& events);
    void fall(EventKind why, std::vector<Event>& events);
    void call_tricks(std::vector<Event>& events);
    // Where the salto for place `i` should start: hoops in order, then the podium.
    double take_off(std::size_t i) const;
    // A cheer for a free trick ends before the next "Alle-op!" (CEL-00132).
    bool room_for_praise() const;

    LevelData level_;
    Tunables tunables_;
    std::vector<Hoop> hoops_; // sorted by x
    std::size_t next_hoop_ = 0;
    std::size_t next_call_ = 0; // the next hoop (or, after them, the podium) to call
    int speed_ups_ = 0;
    std::optional<Podium> podium_;
    std::vector<MicePack> mice_;
    std::vector<Snack> snacks_;
    std::optional<ClownFight> fight_;
    Combo salto_;          // X then B: the salto forward
    Combo backward_salto_; // B then X: the salto backward
    Elephant elephant_;
    Elephant previous_elephant_;
    int salto_hoops_ = 0;     // hoops passed in the jump going on
    int salto_exactness_ = 0; // the best over the hoops of the jump going on
    int salto_speed_ups_ = 0; // speed-ups before the take-off of the jump going on
    std::optional<Leap> leap_; // the jump going on is onto the clown
    bool landed_ = false;     // the jump ended in this step
    bool on_podium_ = false;  // ... on top of the podium
    Cheer cheer_;
    double time_ = 0.0;
    bool finished_ = false;
    bool frightened_ = false;
    double crying_ = 0.0; // seconds left
    std::optional<Knocked> knocked_;
};

} // namespace ce::core::circus
