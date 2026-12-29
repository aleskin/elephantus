#include "core/input/input_frame.hpp"
#include "core/minigames/circus/level/level.hpp"
#include "core/minigames/circus/game/game.hpp"
#include "core/minigames/circus/world/world.hpp"
#include "core/minigames/common/trick_call.hpp"
#include "core/time/fixed_step.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

using ce::core::ButtonsDown;
using ce::core::FixedStep;
using ce::core::GameButton;
using ce::core::InputFrame;
using ce::core::InputTracker;
using ce::core::TrickCall;
using ce::core::circus::Campaign;
using ce::core::circus::ElephantState;
using ce::core::circus::EventKind;
using ce::core::circus::Game;
using ce::core::circus::GamePhase;
using ce::core::circus::Hoop;
using ce::core::circus::LevelData;
using ce::core::circus::Tunables;
using ce::core::circus::World;

namespace
{

constexpr double dt = 1.0 / 120.0;

LevelData level(double length, double start_x)
{
    LevelData data;
    data.title = "test";
    data.location = "arena";
    data.length = length;
    data.start_x = start_x;
    return data;
}

LevelData level_with_hoop(double hoop_x)
{
    LevelData data = level(30.0, 2.0);
    data.objects.push_back(Hoop{hoop_x});
    return data;
}

// Buttons down by their letters: down("ax") is A and X.
ButtonsDown down(std::string_view letters)
{
    ButtonsDown buttons{};
    for (const char letter : letters)
    {
        const auto button = ce::core::button_from_name(std::string(1, letter));
        buttons[static_cast<std::size_t>(button.value())] = true;
    }
    return buttons;
}

int steps_in(double seconds)
{
    return std::max(1, static_cast<int>(std::lround(seconds / dt)));
}

// Plays a world step by step and remembers what happened.
struct Player
{
    World& world;
    InputTracker tracker{};
    std::vector<EventKind> events{};
    double highest = 0.0;

    // Holds the given buttons for the given time (at least one step).
    void run(double seconds, std::string_view letters)
    {
        for (int i = 0; i < steps_in(seconds); ++i)
        {
            for (const auto& event : world.step(tracker.next(down(letters)), dt))
            {
                events.push_back(event.kind);
            }
            highest = std::max(highest, world.elephant().y);
        }
    }

    // Presses A and holds it until the elephant is up on its hind legs (CEL-00073).
    void stand_up()
    {
        run(dt, "a");
        while (world.elephant().state == ElephantState::Rising)
        {
            run(dt, "a");
        }
    }

    // X, then B one step later, while holding the other given buttons.
    void jump(std::string_view also_held)
    {
        const std::string held{also_held};
        run(dt, held + "x");
        run(dt, held);
        run(dt, held + "b");
    }

    bool saw(EventKind kind) const
    {
        return std::find(events.begin(), events.end(), kind) != events.end();
    }
};

// Levels by file name; a level whose start is at its end finishes on the first step.
Game::LevelLoader loader(const std::map<std::string, LevelData>& levels)
{
    return [levels](const std::filesystem::path& path)
    {
        return levels.at(path.string());
    };
}

} // namespace

TEST(InputTracker, PressHoldRelease)
{
    InputTracker tracker;
    const InputFrame idle = tracker.next(down(""));
    EXPECT_FALSE(idle.pressed(GameButton::X));
    EXPECT_FALSE(idle.held(GameButton::X));

    const InputFrame press = tracker.next(down("x"));
    EXPECT_TRUE(press.pressed(GameButton::X));
    EXPECT_TRUE(press.held(GameButton::X));
    EXPECT_FALSE(press.held(GameButton::A));

    const InputFrame hold = tracker.next(down("ax"));
    EXPECT_FALSE(hold.pressed(GameButton::X));
    EXPECT_TRUE(hold.held(GameButton::X));
    EXPECT_TRUE(hold.pressed(GameButton::A));

    const InputFrame release = tracker.next(down("a"));
    EXPECT_TRUE(release.released(GameButton::X));
    EXPECT_FALSE(release.held(GameButton::X));
    EXPECT_FALSE(release.released(GameButton::A));

    EXPECT_FALSE(tracker.next(down("a")).released(GameButton::X));
}

TEST(FixedStep, CountsWholeStepsAndKeepsTheRest)
{
    FixedStep step{100.0};
    EXPECT_DOUBLE_EQ(step.dt(), 0.01);
    EXPECT_EQ(step.advance(0.025), 2);
    EXPECT_EQ(step.advance(0.004), 0);
    EXPECT_EQ(step.advance(0.001), 1);
    EXPECT_EQ(step.advance(-1.0), 0);
}

TEST(FixedStep, LongStallIsCapped)
{
    FixedStep step{8.0};
    EXPECT_EQ(step.advance(10.0), 2);
    EXPECT_EQ(step.advance(0.0), 0);
}

TEST(FixedStep, SixtyFramesPerSecondGiveTwoStepsEach)
{
    FixedStep step;
    int total = 0;
    for (int i = 0; i < 60; ++i)
    {
        total += step.advance(1.0 / 60.0);
    }
    EXPECT_NEAR(total, 120, 1);
}

TEST(Tunables, JumpReachesItsHeight)
{
    const Tunables tunables;
    const double v = tunables.jump_speed();
    EXPECT_NEAR(v * v / (2.0 * tunables.gravity), tunables.jump_height, 1e-9);
    EXPECT_NEAR(tunables.air_time(), 2.0 * v / tunables.gravity, 1e-9);
}

// Owner (2026-12-29, CEL-00055): right in the middle of the time when the jump gets over - 3
// points, up to half of the way to the edge - 2, farther - 1.
TEST(Tunables, TheCloserToTheMiddleTheMoreForTheJump)
{
    Tunables tunables;
    EXPECT_EQ(tunables.exactness(0.0), 3);
    EXPECT_EQ(tunables.exactness(0.09), 3);
    EXPECT_EQ(tunables.exactness(0.11), 2);
    EXPECT_EQ(tunables.exactness(0.49), 2);
    EXPECT_EQ(tunables.exactness(0.51), 1);
    EXPECT_EQ(tunables.exactness(1.0), 1);
    tunables.perfect_share = 0.3;
    EXPECT_EQ(tunables.exactness(0.25), 3);
}

namespace
{

// The exactness of a jump that starts `late` seconds after the best moment; 0 - it did not get
// over the hoop.
int exactness_of_jump(const Hoop& hoop, double speed, double late)
{
    LevelData data = level(60.0, 2.0);
    data.objects.push_back(hoop);
    Tunables tunables;
    tunables.walk_speed = speed;
    World world{data, tunables};
    Player player{world};
    player.stand_up();
    const double start = hoop.x + speed * (late - tunables.air_time() / 2.0);
    while (world.elephant().x + 3.0 * speed * dt < start)
    {
        player.run(dt, "a");
    }
    player.jump("a");
    InputTracker tracker;
    for (int i = 0; i < 200; ++i)
    {
        for (const auto& event : world.step(tracker.next(down("a")), dt))
        {
            if (event.kind == EventKind::SaltoDone)
            {
                return event.exactness;
            }
        }
    }
    return 0;
}

} // namespace

TEST(World, ExactnessIsAShareOfTheTimeWhenTheJumpGetsOver)
{
    Hoop drum{30.0};
    drum.look = Hoop::drum_look;
    Hoop feather{30.0, 1.85};
    feather.look = Hoop::feather_look;
    for (const Hoop& hoop : {Hoop{30.0, Hoop::default_height, 1.0, "stand"}, drum, feather})
    {
        for (const double speed : {3.0, 4.0, 5.25})
        {
            SCOPED_TRACE(testing::Message() << hoop.look << ", " << speed << " m/s");
            Tunables tunables;
            const double edge = ce::core::circus::jump_reach(hoop, tunables, speed) / speed;
            EXPECT_GT(edge, 0.1);
            for (const double side : {-1.0, 1.0})
            {
                EXPECT_EQ(exactness_of_jump(hoop, speed, side * (edge + 0.025)), 0);
                EXPECT_EQ(exactness_of_jump(hoop, speed, side * (edge - 0.025)), 1);
                EXPECT_EQ(exactness_of_jump(hoop, speed, side * edge * 0.3), 2);
            }
            EXPECT_EQ(exactness_of_jump(hoop, speed, 0.0), 3);
        }
    }
}

// Owner (2026-12-29, CEL-00168): as many spectators jump up as the exact jump brought points.
TEST(World, SpectatorsCheerForAnExactJump)
{
    World world{level_with_hoop(14.0)};
    Player player{world};
    player.stand_up();
    player.jump("a");
    player.run(1.0, "a");
    ASSERT_TRUE(player.saw(EventKind::SaltoDone));
    EXPECT_EQ(world.cheer().spectators, 0);

    const Tunables& t = world.tunables();
    while (world.elephant().x + 3.0 * t.walk_speed * dt < 14.0 - t.walk_speed * t.air_time() / 2.0)
    {
        player.run(dt, "a");
    }
    player.events.clear();
    player.jump("a");
    while (!player.saw(EventKind::SaltoDone))
    {
        EXPECT_EQ(world.cheer().spectators, 0);
        player.run(dt, "a");
    }
    EXPECT_EQ(world.cheer().spectators, 3);
    EXPECT_DOUBLE_EQ(world.cheer().x, world.elephant().x);
    EXPECT_DOUBLE_EQ(world.cheer().age, 0.0);
    player.run(0.5, "a");
    EXPECT_NEAR(world.cheer().age, 0.5, 1e-9);
}

TEST(World, FewerSpectatorsForALessExactJumpAndNoneForAFall)
{
    LevelData data = level(60.0, 2.0);
    data.objects = {Hoop{14.0}, Hoop{24.0}, Hoop{34.0}};
    World world{data};
    Player player{world};
    player.stand_up();
    const Tunables& t = world.tunables();
    const auto jump_late = [&](double hoop_x, double late)
    {
        const double start = hoop_x + t.walk_speed * (late - t.air_time() / 2.0);
        while (!world.failed() && world.elephant().x + 3.0 * t.walk_speed * dt < start)
        {
            player.run(dt, "a");
        }
        player.jump("a");
        player.run(t.air_time() + 2.0 * dt, "a");
    };
    jump_late(14.0, 0.05);
    EXPECT_EQ(world.cheer().spectators, 2);
    jump_late(24.0, 0.13);
    EXPECT_EQ(world.cheer().spectators, 1);
    const double age = world.cheer().age;
    jump_late(34.0, 0.2);
    EXPECT_TRUE(world.failed());
    EXPECT_EQ(world.cheer().spectators, 1);
    EXPECT_GT(world.cheer().age, age + 1.0);
}

TEST(World, ASpeedUpOverTheHoopDoesNotChangeTheExactness)
{
    LevelData data = level_with_hoop(14.0);
    data.speed_up = 2.0;
    World world{data};
    Player player{world};
    player.stand_up();
    const Tunables& t = world.tunables();
    while (world.elephant().x + 3.0 * t.walk_speed * dt < 14.0 - t.walk_speed * t.air_time() / 2.0)
    {
        player.run(dt, "a");
    }
    player.jump("a");
    InputTracker tracker;
    int exactness = 0;
    for (int i = 0; i < 100; ++i)
    {
        for (const auto& event : world.step(tracker.next(down("a")), dt))
        {
            exactness = event.kind == EventKind::SaltoDone ? event.exactness : exactness;
        }
    }
    EXPECT_EQ(exactness, 3);
}

TEST(Tunables, EverySpeedUpAddsToTheSaltoAndTheHoopDoublesIt)
{
    const Tunables tunables;
    EXPECT_EQ(tunables.salto_score(0), 5);
    EXPECT_EQ(tunables.salto_score(0, 1), 6);
    EXPECT_EQ(tunables.salto_score(0, 2), 7);
    EXPECT_EQ(tunables.salto_score(1, 2), 14);
}

TEST(TouchesHoop, OnlyTheOpeningIsFree)
{
    const Hoop hoop{10.0};
    const double r = 0.45;
    EXPECT_FALSE(touches_hoop(hoop, 8.0, r, r));
    EXPECT_TRUE(touches_hoop(hoop, 10.0, r, r));
    EXPECT_TRUE(touches_hoop(hoop, 9.7, r, r));
    EXPECT_FALSE(touches_hoop(hoop, 10.0, hoop.height, r));
    EXPECT_TRUE(touches_hoop(hoop, 10.0, hoop.top() - 0.2, r));
    EXPECT_FALSE(touches_hoop(hoop, 10.5, r, r));
}

TEST(TouchesHoop, WithoutRingOnlyTheBottomCounts)
{
    Hoop hoop{10.0};
    hoop.look = Hoop::drum_look;
    const double r = 0.45;
    EXPECT_TRUE(touches_hoop(hoop, 10.0, r, r));
    EXPECT_FALSE(touches_hoop(hoop, 10.0, hoop.height, r));
    EXPECT_FALSE(touches_hoop(hoop, 10.0, hoop.top() - 0.2, r));
    EXPECT_FALSE(touches_hoop(hoop, 10.0, hoop.top() + 1.0, r));
}

TEST(World, ElephantStartsAtTheLevelStart)
{
    const World world{level(30.0, 2.0)};
    EXPECT_DOUBLE_EQ(world.elephant().x, 2.0);
    EXPECT_DOUBLE_EQ(world.elephant().y, 0.0);
    EXPECT_EQ(world.elephant().state, ElephantState::Standing);
    EXPECT_DOUBLE_EQ(world.time(), 0.0);
}

TEST(World, StandsStillUntilAIsHeld)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.run(0.5, "");
    player.jump("");
    player.run(0.5, "y");
    player.run(0.5, "bxy");
    EXPECT_TRUE(player.events.empty());
    EXPECT_EQ(world.elephant().state, ElephantState::Standing);
    EXPECT_DOUBLE_EQ(world.elephant().x, 2.0);
    EXPECT_FALSE(world.failed());
}

TEST(World, HoldingAWalksOnTwoLegs)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.stand_up();
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
    player.run(1.0, "a");
    EXPECT_NEAR(world.elephant().x, 2.0 + world.tunables().walk_speed, 1e-9);
    EXPECT_TRUE(player.events.empty());
}

TEST(World, AFirstLiftsTheElephantOntoItsHindLegs)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    const double rise_time = world.tunables().rise_time;
    ASSERT_GE(rise_time, 0.5);
    player.run(dt, "a");
    EXPECT_EQ(world.elephant().state, ElephantState::Rising);
    player.run(rise_time - dt, "a");
    EXPECT_EQ(world.elephant().state, ElephantState::Rising);
    EXPECT_GT(world.elephant().rise, 0.9);
    EXPECT_LT(world.elephant().rise, 1.0);
    EXPECT_DOUBLE_EQ(world.elephant().x, 2.0);
    player.run(dt, "a");
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
    EXPECT_DOUBLE_EQ(world.elephant().x, 2.0);
    player.run(dt, "a");
    EXPECT_GT(world.elephant().x, 2.0);
    EXPECT_TRUE(player.events.empty());
}

TEST(World, LettingGoWhileRisingPutsItBackWithoutAFall)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.run(0.3, "a");
    ASSERT_EQ(world.elephant().state, ElephantState::Rising);
    const double up = world.elephant().rise;
    player.run(dt, "");
    EXPECT_EQ(world.elephant().state, ElephantState::Rising);
    EXPECT_LT(world.elephant().rise, up);
    EXPECT_GT(world.elephant().rise, 0.0);
    player.run(0.3, "");
    EXPECT_EQ(world.elephant().state, ElephantState::Standing);
    EXPECT_DOUBLE_EQ(world.elephant().rise, 0.0);
    EXPECT_DOUBLE_EQ(world.elephant().x, 2.0);
    player.run(1.0, "");
    EXPECT_FALSE(world.failed());
    EXPECT_TRUE(player.events.empty());
    player.stand_up();
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
}

TEST(World, AOnTheWayDownGetsItUpFromThere)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.run(0.3, "a");
    player.run(0.1, "");
    ASSERT_EQ(world.elephant().state, ElephantState::Rising);
    const double left = world.elephant().rise;
    player.run(dt, "a");
    EXPECT_GT(world.elephant().rise, left);
    player.run(world.tunables().rise_time * (1.0 - left), "a");
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
    EXPECT_TRUE(player.events.empty());
}

TEST(World, NoSaltoWhileRising)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.run(0.1, "a");
    player.jump("a");
    player.run(0.1, "a");
    EXPECT_FALSE(player.saw(EventKind::Jumped));
    player.stand_up();
    player.run(dt, "a");
    EXPECT_FALSE(player.saw(EventKind::Jumped));
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
}

TEST(World, AHeldFromBeforeTheLevelDoesNotWalk)
{
    World world{level(30.0, 2.0)};
    InputFrame still_held;
    still_held.set(GameButton::A, true, true);
    world.step(still_held, dt);
    EXPECT_EQ(world.elephant().state, ElephantState::Standing);

    InputTracker tracker;
    tracker.next(down("a"));
    for (int i = 0; i < steps_in(1.0); ++i)
    {
        world.step(tracker.next(down("a")), dt);
    }
    world.step(tracker.next(down("")), dt);
    EXPECT_EQ(world.elephant().state, ElephantState::Standing);
    EXPECT_DOUBLE_EQ(world.elephant().x, 2.0);
    world.step(tracker.next(down("a")), dt);
    EXPECT_EQ(world.elephant().state, ElephantState::Rising);
}

TEST(World, LettingGoOfAFallsAfterAShortWhile)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.stand_up();
    player.run(1.0, "a");
    player.run(0.29, "");
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
    player.run(0.05, "");
    EXPECT_EQ(world.elephant().state, ElephantState::Fallen);
    EXPECT_TRUE(world.failed());
    EXPECT_TRUE(player.saw(EventKind::Fell));

    const double x = world.elephant().x;
    EXPECT_TRUE(world.step(InputFrame{}, dt).empty());
    EXPECT_DOUBLE_EQ(world.elephant().x, x);
}

TEST(World, XThenBJumpsWithASalto)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.stand_up();
    player.run(0.5, "a");
    player.jump("a");
    EXPECT_TRUE(player.saw(EventKind::Jumped));
    EXPECT_EQ(world.elephant().state, ElephantState::Jumping);

    const double half = world.tunables().air_time() / 2.0;
    player.run(half, "a");
    EXPECT_NEAR(world.elephant().salto, 0.5, 0.02);
    EXPECT_FALSE(player.saw(EventKind::Landed));

    player.run(half, "a");
    EXPECT_TRUE(player.saw(EventKind::Landed));
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
    EXPECT_DOUBLE_EQ(world.elephant().y, 0.0);
    EXPECT_NEAR(player.highest, world.tunables().jump_height, 0.05);
}

TEST(World, NoNeedToHoldAInTheAir)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.stand_up();
    player.run(0.5, "a");
    player.jump("");
    player.run(world.tunables().air_time() - 0.05, "");
    EXPECT_EQ(world.elephant().state, ElephantState::Jumping);
    player.run(0.1, "");
    EXPECT_TRUE(player.saw(EventKind::Landed));
    EXPECT_FALSE(world.failed());
    player.run(world.tunables().fall_grace + 0.05, "");
    EXPECT_TRUE(player.saw(EventKind::Fell));
}

TEST(World, WaitingForBAfterXKeepsTheElephantUp)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.stand_up();
    player.run(0.5, "a");
    player.run(dt, "x");
    player.run(0.35, "");
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
    player.run(dt, "b");
    EXPECT_TRUE(player.saw(EventKind::Jumped));
}

TEST(World, LateBDoesNotJump)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.stand_up();
    player.run(0.5, "a");
    player.run(dt, "ax");
    player.run(world.tunables().salto_window + 0.05, "a");
    player.run(dt, "ab");
    EXPECT_FALSE(player.saw(EventKind::Jumped));
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
}

TEST(World, XThenBTurnsForward)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.stand_up();
    player.run(0.5, "a");
    player.jump("a");
    ASSERT_EQ(world.elephant().state, ElephantState::Jumping);
    EXPECT_FALSE(world.elephant().backward);
}

TEST(World, BThenXIsTheBackwardSalto)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.stand_up();
    player.run(0.5, "a");
    player.run(dt, "ab");
    player.run(dt, "a");
    player.run(dt, "ax");
    EXPECT_TRUE(player.saw(EventKind::Jumped));
    ASSERT_EQ(world.elephant().state, ElephantState::Jumping);
    EXPECT_TRUE(world.elephant().backward);

    player.run(world.tunables().air_time() + 0.05, "a");
    EXPECT_TRUE(player.saw(EventKind::Landed));
    EXPECT_FALSE(world.failed());
}

TEST(World, TheBackwardSaltoIsAJumpInPlace)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.stand_up();
    player.run(0.5, "a");
    player.run(dt, "ab");
    player.run(dt, "a");
    player.run(dt, "ax");
    ASSERT_EQ(world.elephant().state, ElephantState::Jumping);
    const double x = world.elephant().x;
    while (world.elephant().state == ElephantState::Jumping)
    {
        player.run(dt, "a");
        EXPECT_DOUBLE_EQ(world.elephant().x, x);
    }
    EXPECT_TRUE(player.saw(EventKind::Landed));
    EXPECT_FALSE(world.failed());
    player.run(0.5, "a");
    EXPECT_GT(world.elephant().x, x);
}

TEST(World, TheBackwardSaltoDoesNotCarryOverAHoop)
{
    World world{level_with_hoop(14.0)};
    Player player{world};
    const Tunables& t = world.tunables();
    const double take_off = 14.0 - t.walk_speed * t.air_time() / 2.0;
    player.stand_up();
    player.run((take_off - 2.0) / t.walk_speed, "a");
    player.run(dt, "ab");
    player.run(dt, "a");
    player.run(dt, "ax");
    player.run(t.air_time() + 0.05, "a");
    EXPECT_TRUE(player.saw(EventKind::Landed));
    EXPECT_FALSE(player.saw(EventKind::HoopPassed));
    EXPECT_LT(world.elephant().x, 14.0);
    player.run(3.0, "a");
    EXPECT_TRUE(player.saw(EventKind::HoopTouched));
    EXPECT_FALSE(player.saw(EventKind::HoopPassed));
}

TEST(World, WaitingForXAfterBKeepsTheElephantUp)
{
    World world{level(30.0, 2.0)};
    Player player{world};
    player.stand_up();
    player.run(0.5, "a");
    player.run(dt, "b");
    player.run(0.35, "");
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
    player.run(dt, "x");
    EXPECT_TRUE(player.saw(EventKind::Jumped));
    EXPECT_TRUE(world.elephant().backward);
}

TEST(World, WalkingIntoAHoopTouchesIt)
{
    World world{level_with_hoop(14.0)};
    Player player{world};
    player.stand_up();
    player.run(6.0, "a");
    EXPECT_TRUE(player.saw(EventKind::HoopTouched));
    EXPECT_FALSE(player.saw(EventKind::HoopPassed));
    EXPECT_TRUE(world.failed());
    EXPECT_LT(world.elephant().x, 14.0);
}

TEST(World, JumpingThroughAHoopPassesIt)
{
    World world{level_with_hoop(14.0)};
    Player player{world};
    // Take off so that the top of the jump is right at the hoop.
    const Tunables& t = world.tunables();
    const double take_off = 14.0 - t.walk_speed * t.air_time() / 2.0;
    player.stand_up();
    player.run((take_off - 2.0) / t.walk_speed, "a");
    player.jump("a");
    player.run(2.0, "a");
    EXPECT_TRUE(player.saw(EventKind::Jumped));
    EXPECT_TRUE(player.saw(EventKind::HoopPassed));
    EXPECT_TRUE(player.saw(EventKind::Landed));
    EXPECT_FALSE(player.saw(EventKind::HoopTouched));
    EXPECT_FALSE(world.failed());
    EXPECT_GT(world.elephant().x, 15.0);
}

// The big feather stands without a ring (owner, 2026-12-15): a jump a little early
// or late still clears it.
TEST(World, TheBigFeatherWithoutARingIsClearedWithSomeSlack)
{
    for (const double off : {-0.06, 0.0, 0.06})
    {
        LevelData data = level(30.0, 2.0);
        Hoop feather{14.0};
        feather.height = 1.85;
        feather.look = Hoop::feather_look;
        data.objects.push_back(feather);
        World world{data};
        Player player{world};
        const Tunables& t = world.tunables();
        const double take_off = 14.0 - t.walk_speed * t.air_time() / 2.0;
        player.stand_up();
        player.run((take_off - 2.0) / t.walk_speed + off, "a");
        player.jump("a");
        player.run(2.0, "a");
        EXPECT_TRUE(player.saw(EventKind::HoopPassed)) << off;
        EXPECT_FALSE(player.saw(EventKind::HoopTouched)) << off;
    }
}

TEST(World, EveryHoopPassedSpeedsUpByTheLevelNumber)
{
    LevelData data = level_with_hoop(14.0);
    data.objects.push_back(Hoop{24.0});
    data.speed_up = 0.5;
    World world{data};
    Player player{world};
    const Tunables& t = world.tunables();
    EXPECT_DOUBLE_EQ(world.speed(), t.walk_speed);
    const double take_off = 14.0 - t.walk_speed * t.air_time() / 2.0;
    player.stand_up();
    player.run((take_off - 2.0) / t.walk_speed, "a");
    player.jump("a");
    player.run(1.0, "a");
    ASSERT_TRUE(player.saw(EventKind::HoopPassed));
    EXPECT_DOUBLE_EQ(world.speed(), t.walk_speed + 0.5);
    const double x = world.elephant().x;
    player.run(1.0, "a");
    EXPECT_NEAR(world.elephant().x - x, t.walk_speed + 0.5, 0.01);
}

TEST(World, WithoutSpeedUpTheSpeedStays)
{
    World world{level_with_hoop(14.0)};
    Player player{world};
    const Tunables& t = world.tunables();
    const double take_off = 14.0 - t.walk_speed * t.air_time() / 2.0;
    player.stand_up();
    player.run((take_off - 2.0) / t.walk_speed, "a");
    player.jump("a");
    player.run(1.0, "a");
    ASSERT_TRUE(player.saw(EventKind::HoopPassed));
    EXPECT_DOUBLE_EQ(world.speed(), t.walk_speed);
}

namespace
{

void backward_salto(World& world, Player& player)
{
    player.run(dt, "ab");
    player.run(dt, "a");
    player.run(dt, "ax");
    ASSERT_EQ(world.elephant().state, ElephantState::Jumping);
    ASSERT_TRUE(world.elephant().backward);
}

void land(World& world, Player& player)
{
    while (world.elephant().state == ElephantState::Jumping)
    {
        player.run(dt, "a");
    }
}

} // namespace

TEST(World, TheBackwardSaltoTakesOneSpeedUpOffOnLanding)
{
    LevelData data = level_with_hoop(14.0);
    data.objects.push_back(Hoop{20.0});
    data.length = 60.0;
    data.speed_up = 0.5;
    World world{data};
    Player player{world};
    const Tunables& t = world.tunables();
    const double take_off = 14.0 - t.walk_speed * t.air_time() / 2.0;
    player.stand_up();
    player.run((take_off - 2.0) / t.walk_speed, "a");
    player.jump("a");
    land(world, player);
    const double second = 20.0 - (t.walk_speed + 0.5) * t.air_time() / 2.0;
    player.run((second - world.elephant().x) / (t.walk_speed + 0.5), "a");
    player.jump("a");
    land(world, player);
    ASSERT_EQ(world.speed_ups(), 2);
    ASSERT_FALSE(world.failed());

    backward_salto(world, player);
    EXPECT_EQ(world.speed_ups(), 2);
    land(world, player);
    EXPECT_FALSE(world.failed());
    EXPECT_EQ(world.speed_ups(), 1);
    EXPECT_DOUBLE_EQ(world.speed(), t.walk_speed + 0.5);
}

TEST(World, TheBackwardSaltoNeverGoesBelowTheStartingSpeed)
{
    LevelData data = level(30.0, 2.0);
    data.speed_up = 0.5;
    World world{data};
    Player player{world};
    player.stand_up();
    player.run(0.5, "a");
    backward_salto(world, player);
    land(world, player);
    EXPECT_FALSE(world.failed());
    EXPECT_EQ(world.speed_ups(), 0);
    EXPECT_DOUBLE_EQ(world.speed(), world.tunables().walk_speed);
}

TEST(World, TheBackwardSlowdownComesFromTheTunables)
{
    LevelData data = level_with_hoop(14.0);
    data.objects.push_back(Hoop{20.0});
    data.length = 60.0;
    data.speed_up = 0.5;
    Tunables tunables;
    tunables.backward_slowdown = 0.0;
    World world{data, tunables};
    Player player{world};
    const Tunables& t = world.tunables();
    const double take_off = 14.0 - t.walk_speed * t.air_time() / 2.0;
    player.stand_up();
    player.run((take_off - 2.0) / t.walk_speed, "a");
    player.jump("a");
    land(world, player);
    ASSERT_EQ(world.speed_ups(), 1);
    backward_salto(world, player);
    land(world, player);
    EXPECT_EQ(world.speed_ups(), 1);
}

TEST(World, JumpingTooEarlyTouchesTheHoop)
{
    World world{level_with_hoop(14.0)};
    Player player{world};
    player.stand_up();
    player.run(2.5, "a");
    player.jump("a");
    player.run(3.0, "a");
    EXPECT_TRUE(player.saw(EventKind::HoopTouched));
    EXPECT_TRUE(world.failed());
}

TEST(World, ReachingTheEndFinishesTheLevelOnce)
{
    World world{level(10.0, 10.0)};
    const auto first = world.step(InputFrame{}, dt);
    ASSERT_EQ(first.size(), 1u);
    EXPECT_EQ(first[0].kind, EventKind::LevelFinished);
    EXPECT_TRUE(world.finished());
    EXPECT_TRUE(world.step(InputFrame{}, dt).empty());
}

namespace
{

// Start x = 2, podium x = 12..14: walking from the start takes the elephant to the podium.
LevelData level_with_podium()
{
    LevelData data = level(20.0, 2.0);
    data.objects.push_back(ce::core::circus::Podium{13.0, 2.0, 0.5});
    return data;
}

// Walks on two legs until the middle of the elephant is at x, then jumps.
void walk_to_and_jump(Player& player, double x)
{
    player.stand_up();
    while (player.world.elephant().x < x && !player.world.failed())
    {
        player.run(dt, "a");
    }
    player.jump("a");
}

} // namespace

TEST(World, WithAPodiumTheEndOfThePathDoesNotFinish)
{
    LevelData data = level(10.0, 10.0);
    data.objects.push_back(ce::core::circus::Podium{5.0, 2.0, 0.5});
    World world{data};
    EXPECT_TRUE(world.step(InputFrame{}, dt).empty());
    EXPECT_FALSE(world.finished());
}

TEST(World, LandingOnThePodiumFinishesTheLevel)
{
    World world{level_with_podium()};
    Player player{world};
    walk_to_and_jump(player, 10.5);
    player.run(1.0, "a");
    EXPECT_TRUE(player.saw(EventKind::LevelFinished));
    EXPECT_TRUE(world.finished());
    EXPECT_FALSE(world.failed());
    EXPECT_DOUBLE_EQ(world.elephant().y, 0.5);
    EXPECT_GE(world.elephant().x, 12.0);
    EXPECT_LE(world.elephant().x, 14.0);
    EXPECT_EQ(world.elephant().state, ElephantState::Greeting);
    EXPECT_TRUE(player.saw(EventKind::SaltoDone));
}

TEST(World, WalkingIntoThePodiumIsAFall)
{
    World world{level_with_podium()};
    Player player{world};
    player.stand_up();
    player.run(5.0, "a");
    EXPECT_TRUE(player.saw(EventKind::PodiumHit));
    EXPECT_TRUE(world.failed());
    EXPECT_FALSE(world.finished());
}

TEST(World, JumpingShortOfThePodiumHitsItsSide)
{
    World world{level_with_podium()};
    Player player{world};
    walk_to_and_jump(player, 9.6);
    player.run(1.0, "a");
    EXPECT_TRUE(player.saw(EventKind::PodiumHit));
    EXPECT_FALSE(world.finished());
}

TEST(World, FlyingOverThePodiumOntoTheFloorIsAFall)
{
    LevelData data = level(20.0, 2.0);
    data.objects.push_back(ce::core::circus::Podium{13.0, 0.6, 0.5});
    World world{data};
    Player player{world};
    walk_to_and_jump(player, 11.5);
    player.run(1.0, "a");
    EXPECT_TRUE(player.saw(EventKind::Fell));
    EXPECT_TRUE(world.failed());
    EXPECT_FALSE(world.finished());
}

TEST(Game, HittingThePodiumStartsTheLevelOver)
{
    Game game{Campaign{{"a"}}, loader({{"a", level_with_podium()}})};
    InputTracker tracker;
    for (int i = 0; i < steps_in(4.0); ++i)
    {
        game.step(tracker.next(down("a")), dt);
    }
    EXPECT_EQ(game.phase(), ce::core::circus::GamePhase::LevelFailed);
}

TEST(Game, GoesThroughLevelsToTheEnd)
{
    Game game{Campaign{{"a", "b"}}, loader({{"a", level(10.0, 10.0)}, {"b", level(20.0, 20.0)}})};
    EXPECT_EQ(game.level_count(), 2u);
    EXPECT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_EQ(game.level_index(), 0u);

    game.next_level();
    EXPECT_EQ(game.level_index(), 0u);

    EXPECT_EQ(game.step(InputFrame{}, dt).size(), 1u);
    EXPECT_EQ(game.phase(), GamePhase::LevelComplete);
    EXPECT_TRUE(game.step(InputFrame{}, dt).empty());

    game.next_level();
    EXPECT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_EQ(game.level_index(), 1u);
    EXPECT_DOUBLE_EQ(game.world().level().length, 20.0);

    game.step(InputFrame{}, dt);
    EXPECT_EQ(game.phase(), GamePhase::CampaignComplete);
    game.next_level();
    EXPECT_EQ(game.phase(), GamePhase::CampaignComplete);
    EXPECT_EQ(game.level_index(), 1u);
}

namespace
{

// Plays a game step by step with the given buttons held.
struct GamePlayer
{
    Game& game;
    InputTracker tracker{};

    void run(double seconds, std::string_view letters)
    {
        for (int i = 0; i < steps_in(seconds); ++i)
        {
            game.step(tracker.next(down(letters)), dt);
        }
    }

    // Presses A and holds it until the elephant is up on its hind legs (CEL-00073).
    void stand_up()
    {
        run(dt, "a");
        while (game.world().elephant().state == ElephantState::Rising)
        {
            run(dt, "a");
        }
    }

    // Stands up, then lets go of A: a fall, and the pause after it.
    void fall()
    {
        stand_up();
        run(0.5, "a");
        run(0.4, "");
        run(1.1, "");
    }

    // Through the hoop at x = 14 from the start at x = 2, the top of the jump at the hoop.
    void pass_hoop()
    {
        const Tunables& t = game.world().tunables();
        const double take_off = 14.0 - t.walk_speed * t.air_time() / 2.0;
        stand_up();
        run((take_off - 2.0) / t.walk_speed - 2.0 * dt, "a");
        run(dt, "ax");
        run(dt, "ab");
        run(2.0, "a");
    }
};

} // namespace

// 5 twice, and 3 for the exact jump (CEL-00055).
TEST(Game, ThirteenPointsForAnExactSaltoThroughAHoop)
{
    Game game{Campaign{{"a"}}, loader({{"a", level_with_hoop(14.0)}})};
    GamePlayer player{game};
    player.pass_hoop();
    ASSERT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_EQ(game.level_score(), 13);
    EXPECT_EQ(game.score(), 0);
    EXPECT_EQ(game.best(), 0);
}

TEST(Game, ThePodiumAddsTheLevelPointsToTheTotal)
{
    Game game{Campaign{{"a", "b"}},
              loader({{"a", level_with_hoop(14.0)}, {"b", level_with_hoop(14.0)}})};
    GamePlayer player{game};
    player.pass_hoop();
    player.run(10.0, "a");
    ASSERT_EQ(game.phase(), GamePhase::LevelComplete);
    EXPECT_EQ(game.level_score(), 13);
    EXPECT_EQ(game.score(), 13);
    EXPECT_EQ(game.best(), 13);
    player.run(dt, "");
    player.run(dt, "a");
    ASSERT_EQ(game.level_index(), 1u);
    EXPECT_EQ(game.level_score(), 0);
    EXPECT_EQ(game.score(), 13);
}

TEST(Game, PointsWonFlyUpForAWhile)
{
    Game game{Campaign{{"a"}}, loader({{"a", level_with_hoop(14.0)}})};
    GamePlayer player{game};
    const Tunables& t = game.world().tunables();
    const double take_off = 14.0 - t.walk_speed * t.air_time() / 2.0;
    player.stand_up();
    player.run((take_off - 2.0) / t.walk_speed - 2.0 * dt, "a");
    player.run(dt, "ax");
    player.run(dt, "ab");
    EXPECT_TRUE(game.gains().empty());
    while (game.level_score() == 0 && game.phase() == GamePhase::Playing)
    {
        player.run(dt, "a");
    }
    ASSERT_EQ(game.gains().size(), 1u);
    EXPECT_EQ(game.gains().front().points, 13);
    player.run(ce::core::points_gain_time + dt, "a");
    EXPECT_TRUE(game.gains().empty());
}

TEST(Game, AfterASpeedUpTheSaltoGivesMore)
{
    LevelData data = level_with_hoop(14.0);
    data.speed_up = 0.5;
    Game game{Campaign{{"a"}}, loader({{"a", data}})};
    GamePlayer player{game};
    player.pass_hoop();
    ASSERT_EQ(game.world().speed_ups(), 1);
    ASSERT_EQ(game.level_score(), 13);
    player.run(dt, "ax");
    player.run(dt, "ab");
    player.run(1.0, "a");
    ASSERT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_EQ(game.level_score(), 19);
}

TEST(Game, NoSpeedUpNoBonus)
{
    Game game{Campaign{{"a"}}, loader({{"a", level_with_hoop(14.0)}})};
    GamePlayer player{game};
    player.pass_hoop();
    EXPECT_EQ(game.world().speed_ups(), 0);
    player.run(dt, "ax");
    player.run(dt, "ab");
    player.run(1.0, "a");
    EXPECT_EQ(game.level_score(), 18);
}

TEST(Game, FivePointsForASaltoWithoutAHoop)
{
    Game game{Campaign{{"a"}}, loader({{"a", level(30.0, 2.0)}})};
    GamePlayer player{game};
    player.stand_up();
    player.run(0.5, "a");
    player.run(dt, "ax");
    player.run(dt, "ab");
    EXPECT_EQ(game.level_score(), 0);
    player.run(1.0, "a");
    EXPECT_EQ(game.level_score(), 5);

    player.run(dt, "ab");
    player.run(dt, "ax");
    player.run(1.0, "a");
    EXPECT_EQ(game.level_score(), 10);
}

TEST(Game, NoPointsForASaltoThatEndsInAFall)
{
    LevelData data = level(20.0, 2.0);
    data.objects.push_back(ce::core::circus::Podium{13.0, 0.6, 0.5});
    Game game{Campaign{{"a"}}, loader({{"a", data}})};
    GamePlayer player{game};
    player.stand_up();
    while (game.world().elephant().x < 11.5)
    {
        player.run(dt, "a");
    }
    player.run(dt, "ax");
    player.run(dt, "ab");
    player.run(1.0, "a");
    ASSERT_EQ(game.phase(), GamePhase::LevelFailed);
    EXPECT_EQ(game.level_score(), 0);
    EXPECT_EQ(game.score(), 0);
}

TEST(Game, AFallTakesAnAttemptAndBurnsTheLevelPoints)
{
    Game game{Campaign{{"a"}}, loader({{"a", level_with_hoop(14.0)}})};
    GamePlayer player{game};
    EXPECT_EQ(game.attempt(), 1);
    EXPECT_EQ(game.attempt_count(), 3);
    player.pass_hoop();
    EXPECT_EQ(game.level_score(), 13);
    player.run(0.4, "");
    ASSERT_EQ(game.phase(), GamePhase::LevelFailed);
    EXPECT_EQ(game.level_score(), 13);
    EXPECT_EQ(game.score(), 0);
    EXPECT_EQ(game.attempt(), 1);

    player.run(1.1, "");
    EXPECT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_EQ(game.attempt(), 2);
    EXPECT_EQ(game.level_score(), 0);
    player.pass_hoop();
    player.run(10.0, "a");
    ASSERT_EQ(game.phase(), GamePhase::CampaignComplete);
    EXPECT_EQ(game.score(), 13);
    EXPECT_EQ(game.best(), 13);
}

TEST(Game, ThreeFallsAndTheGameIsOver)
{
    Game game{Campaign{{"a"}}, loader({{"a", level(30.0, 2.0)}})};
    GamePlayer player{game};
    player.fall();
    player.fall();
    EXPECT_EQ(game.attempt(), 3);
    EXPECT_EQ(game.attempts_left(), 0);
    player.fall();
    EXPECT_EQ(game.phase(), GamePhase::GameOver);
    player.run(dt, "a");
    EXPECT_EQ(game.phase(), GamePhase::Done);
}

TEST(Game, AFallStartsThisLevelOverNotTheFirst)
{
    Game game{Campaign{{"a", "b"}},
              loader({{"a", level_with_hoop(14.0)}, {"b", level_with_hoop(14.0)}})};
    GamePlayer player{game};
    player.pass_hoop();
    player.run(10.0, "a");
    ASSERT_EQ(game.phase(), GamePhase::LevelComplete);
    EXPECT_EQ(game.score(), 13);
    EXPECT_EQ(game.best(), 13);
    player.run(dt, "");
    player.run(dt, "a");
    ASSERT_EQ(game.level_index(), 1u);
    player.run(dt, "");

    player.pass_hoop();
    EXPECT_EQ(game.level_score(), 13);
    EXPECT_EQ(game.score(), 13);
    player.run(0.4, "");
    ASSERT_EQ(game.phase(), GamePhase::LevelFailed);
    EXPECT_EQ(game.score(), 13);
    player.run(1.1, "");
    EXPECT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_EQ(game.level_index(), 1u);
    EXPECT_EQ(game.attempt(), 2);
    EXPECT_DOUBLE_EQ(game.world().elephant().x, 2.0);
}

TEST(Game, HoldingAPastTheNextLevelDoesNotStartTheWalk)
{
    Game game{Campaign{{"a", "b"}},
              loader({{"a", level_with_hoop(14.0)}, {"b", level_with_hoop(14.0)}})};
    GamePlayer player{game};
    player.pass_hoop();
    player.run(10.0, "a");
    ASSERT_EQ(game.phase(), GamePhase::LevelComplete);
    player.run(dt, "");
    player.run(1.0, "a");
    ASSERT_EQ(game.level_index(), 1u);
    EXPECT_EQ(game.world().elephant().state, ElephantState::Standing);
    player.run(1.0, "");
    EXPECT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_EQ(game.attempt(), 1);
    player.run(dt, "a");
    EXPECT_EQ(game.world().elephant().state, ElephantState::Rising);
}

TEST(Game, AFallStartsTheLevelOverAtTheFirstSpeed)
{
    LevelData data = level_with_hoop(14.0);
    data.speed_up = 0.5;
    Game game{Campaign{{"a"}}, loader({{"a", data}})};
    GamePlayer player{game};
    player.pass_hoop();
    EXPECT_DOUBLE_EQ(game.world().speed(), 3.5);
    player.run(0.4, "");
    player.run(1.1, "");
    ASSERT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_DOUBLE_EQ(game.world().speed(), 3.0);
}

TEST(Game, TheLastLevelEndsTheGame)
{
    Game game{Campaign{{"a", "b"}}, loader({{"a", level(10.0, 10.0)}, {"b", level(20.0, 20.0)}})};
    GamePlayer player{game};
    player.run(dt, "");
    ASSERT_EQ(game.phase(), GamePhase::LevelComplete);
    player.run(dt, "a");
    EXPECT_EQ(game.level_index(), 1u);
    player.run(dt, "");
    ASSERT_EQ(game.phase(), GamePhase::CampaignComplete);
    EXPECT_EQ(game.attempt(), 1);
    player.run(dt, "a");
    EXPECT_EQ(game.phase(), GamePhase::Done);
}

TEST(Game, AttemptsAndPointsFromTheNumbers)
{
    Tunables tunables;
    tunables.attempts = 1.0;
    tunables.salto_points = 2.0;
    tunables.hoop_multiplier = 3.0;
    Game game{Campaign{{"a"}}, loader({{"a", level_with_hoop(14.0)}}), tunables};
    GamePlayer player{game};
    player.pass_hoop();
    EXPECT_EQ(game.level_score(), 9);
    player.run(10.0, "a");
    EXPECT_EQ(game.phase(), GamePhase::CampaignComplete);
    EXPECT_EQ(game.best(), 9);

    Game falls{Campaign{{"a"}}, loader({{"a", level(30.0, 2.0)}}), tunables};
    GamePlayer{falls}.fall();
    EXPECT_EQ(falls.phase(), GamePhase::GameOver);
}

TEST(Game, TheRecordIsBeatenOnlyByMorePointsOnThePodium)
{
    for (const int record : {0, 12, 13, 14})
    {
        SCOPED_TRACE(record);
        Game game{Campaign{{"a"}}, loader({{"a", level_with_hoop(14.0)}}), Tunables{}, record};
        GamePlayer player{game};
        player.pass_hoop();
        EXPECT_FALSE(game.record_beaten());
        player.run(10.0, "a");
        ASSERT_EQ(game.score(), 13);
        EXPECT_EQ(game.record_beaten(), record < 13);
    }
}

TEST(Game, RecordIsTheFileOrThisRun)
{
    Game game{Campaign{{"a"}}, loader({{"a", level_with_hoop(14.0)}}), Tunables{}, 3};
    GamePlayer player{game};
    EXPECT_EQ(game.record(), 3);
    EXPECT_EQ(game.record(), 3);
    player.pass_hoop();
    EXPECT_EQ(game.record(), 3);
    player.run(10.0, "a");
    EXPECT_EQ(game.record(), 13);
}

TEST(Game, AAfterTheLevelMovesOn)
{
    Game game{Campaign{{"a", "b"}}, loader({{"a", level(10.0, 10.0)}, {"b", level(20.0, 5.0)}})};
    InputTracker tracker;
    game.step(tracker.next(down("")), dt);
    ASSERT_EQ(game.phase(), GamePhase::LevelComplete);
    game.step(tracker.next(down("bxy")), dt);
    EXPECT_EQ(game.phase(), GamePhase::LevelComplete);
    game.step(tracker.next(down("abxy")), dt);
    EXPECT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_EQ(game.level_index(), 1u);
    game.step(tracker.next(down("a")), dt);
    EXPECT_EQ(game.level_index(), 1u);
}

TEST(Game, AFallStartsTheLevelOver)
{
    Game game{Campaign{{"a"}}, loader({{"a", level(30.0, 2.0)}})};
    InputTracker tracker;
    auto run = [&](double seconds, std::string_view letters)
    {
        for (int i = 0; i < steps_in(seconds); ++i)
        {
            game.step(tracker.next(down(letters)), dt);
        }
    };
    run(0.6, "a");
    run(0.4, "");
    ASSERT_EQ(game.phase(), GamePhase::LevelFailed);
    EXPECT_TRUE(game.world().failed());

    run(0.9, "a");
    EXPECT_EQ(game.phase(), GamePhase::LevelFailed);
    run(0.2, "");
    EXPECT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_EQ(game.world().elephant().state, ElephantState::Standing);
    EXPECT_DOUBLE_EQ(game.world().elephant().x, 2.0);
    EXPECT_LT(game.world().time(), 0.2);
}

TEST(Game, LevelInProgressStaysPlaying)
{
    Game game{Campaign{{"a"}}, loader({{"a", level(10.0, 1.0)}})};
    for (int i = 0; i < 240; ++i)
    {
        game.step(InputFrame{}, dt);
    }
    EXPECT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_NEAR(game.world().time(), 2.0, 1e-9);
}

TEST(Game, EmptyCampaignIsAnError)
{
    EXPECT_THROW((Game{Campaign{}, loader({})}), std::invalid_argument);
}

TEST(Smoothness, ElephantOnScreenMovesEvenlyWithUnevenFrames)
{
    World world{level(200.0, 2.0)};
    InputTracker tracker;
    FixedStep clock;
    const InputFrame press = tracker.next(down("a"));
    world.step(press, clock.dt());
    while (world.elephant().state != ElephantState::Walking)
    {
        world.step(tracker.next(down("a")), clock.dt());
    }
    const double speed = world.speed();

    const auto shown_x = [&]()
    {
        return ce::core::circus::blend(world.previous_elephant(), world.elephant(), clock.alpha())
            .x;
    };
    double last = shown_x();
    double worst_error = 0.0;
    double worst_raw_error = 0.0;
    double last_raw = world.elephant().x;
    for (int frame = 0; frame < 120; ++frame)
    {
        const double frame_time = frame % 3 == 0 ? 0.017 : 0.016;
        const int steps = clock.advance(frame_time);
        for (int i = 0; i < steps; ++i)
        {
            world.step(tracker.next(down("a")), clock.dt());
        }
        const double now = shown_x();
        if (frame == 0)
        {
            last = now;
            last_raw = world.elephant().x;
            continue;
        }
        worst_error = std::max(worst_error, std::abs((now - last) - speed * frame_time));
        worst_raw_error = std::max(worst_raw_error,
                                   std::abs((world.elephant().x - last_raw) - speed * frame_time));
        last = now;
        last_raw = world.elephant().x;
    }
    ASSERT_EQ(world.elephant().state, ElephantState::Walking);
    EXPECT_LT(worst_error, speed * 0.0005);
    EXPECT_GT(worst_raw_error, speed * 0.003);
}

TEST(Smoothness, RestartIsNotSmoothed)
{
    ce::core::circus::Elephant before;
    before.x = 50.0;
    ce::core::circus::Elephant after;
    after.x = 2.0;
    EXPECT_DOUBLE_EQ(ce::core::circus::blend(before, after, 0.3).x, 2.0);
}

TEST(FixedStep, AlphaIsTheShareOfTheNextStep)
{
    FixedStep step{100.0};
    step.advance(0.025);
    EXPECT_NEAR(step.alpha(), 0.5, 1e-9);
}

TEST(World, OnThePodiumTheElephantGreetsTheAudienceWithoutMoving)
{
    World world{level_with_podium()};
    Player player{world};
    walk_to_and_jump(player, 10.5);
    player.run(1.0, "a");
    ASSERT_EQ(world.elephant().state, ElephantState::Greeting);
    const double x = world.elephant().x;
    const double greeting = world.elephant().greeting;
    player.run(2.0, "");
    EXPECT_EQ(world.elephant().state, ElephantState::Greeting);
    EXPECT_DOUBLE_EQ(world.elephant().x, x);
    EXPECT_DOUBLE_EQ(world.elephant().y, 0.5);
    EXPECT_NEAR(world.elephant().greeting - greeting, 2.0, 1e-6);
}

TEST(TrickCall, ComesLeadSecondsBeforeTheTakeOff)
{
    EXPECT_EQ(ce::core::check_trick_call(0.0, 4.0, 10.0, 0.9), TrickCall::Wait);
    EXPECT_EQ(ce::core::check_trick_call(6.3, 4.0, 10.0, 0.9), TrickCall::Wait);
    EXPECT_EQ(ce::core::check_trick_call(6.4, 4.0, 10.0, 0.9), TrickCall::Now);
    EXPECT_EQ(ce::core::check_trick_call(10.0, 4.0, 10.0, 0.9), TrickCall::Now);
    EXPECT_EQ(ce::core::check_trick_call(10.1, 4.0, 10.0, 0.9), TrickCall::Missed);
}

TEST(TrickCall, RoomForACheerEndsBeforeTheNextCall)
{
    EXPECT_TRUE(ce::core::room_before_call(0.0, 4.0, 10.0, 0.45, 0.8));
    EXPECT_TRUE(ce::core::room_before_call(5.0, 4.0, 10.0, 0.45, 0.8));
    EXPECT_FALSE(ce::core::room_before_call(6.0, 4.0, 10.0, 0.45, 0.8));
    EXPECT_TRUE(ce::core::room_before_call(11.0, 4.0, 10.0, 0.45, 0.8));
    EXPECT_TRUE(ce::core::room_before_call(6.0, 0.0, 10.0, 0.45, 0.8));
}

TEST(Tunables, TimeDownToAHeight)
{
    const Tunables t;
    EXPECT_NEAR(t.time_down_to(0.0), t.air_time(), 1e-9);
    EXPECT_NEAR(t.time_down_to(t.jump_height), t.air_time() / 2.0, 1e-9);
    EXPECT_NEAR(t.time_down_to(t.jump_height + 1.0), t.air_time() / 2.0, 1e-9);
}

namespace
{

// Walks on two legs and jumps `call_lead` seconds after every "Alle-op!", as the voice says.
void jump_on_the_call(Player& player)
{
    player.stand_up();
    const double lead = player.world.tunables().call_lead;
    std::size_t calls = 0;
    for (int i = 0; i < 20000 && !player.world.failed() && !player.world.finished(); ++i)
    {
        player.run(dt, "a");
        const auto now = static_cast<std::size_t>(
            std::count(player.events.begin(), player.events.end(), EventKind::TrickCall));
        if (now > calls)
        {
            calls = now;
            player.run(lead - 2.0 * dt, "a");
            player.jump("a");
        }
    }
}

bool has_mice(const LevelData& data);

long count_of(const Player& player, EventKind kind)
{
    return std::count(player.events.begin(), player.events.end(), kind);
}

} // namespace

TEST(World, NoAlleOpWithoutObjects)
{
    World world{level(10.0, 2.0)};
    Player player{world};
    player.stand_up();
    player.run(3.0, "a");
    EXPECT_FALSE(player.saw(EventKind::TrickCall));
}

TEST(World, JumpingOnTheAlleOpPassesTheHoop)
{
    World world{level_with_hoop(14.0)};
    Player player{world};
    jump_on_the_call(player);
    EXPECT_EQ(count_of(player, EventKind::TrickCall), 1);
    EXPECT_TRUE(player.saw(EventKind::HoopPassed));
    EXPECT_FALSE(player.saw(EventKind::HoopTouched));
}

TEST(World, JumpingOnTheAlleOpLandsOnThePodium)
{
    World world{level_with_podium()};
    Player player{world};
    jump_on_the_call(player);
    EXPECT_EQ(count_of(player, EventKind::TrickCall), 1);
    EXPECT_TRUE(world.finished());
    EXPECT_FALSE(world.failed());
}

TEST(World, NoAlleOpOnceTheHeroIsPastTheTakeOff)
{
    World world{level_with_hoop(14.0)};
    Player player{world};
    player.stand_up();
    player.run(dt, "a");
    EXPECT_FALSE(player.saw(EventKind::TrickCall));
    World late{level_with_hoop(2.5)};
    Player late_player{late};
    late_player.stand_up();
    late_player.run(0.1, "a");
    EXPECT_FALSE(late_player.saw(EventKind::TrickCall));
}

// Owner (2026-12-20, CEL-00129): a salto of its own makes the ringmaster cheer; a salto
// through a hoop or onto the podium does not - those have their own sounds.
TEST(World, FreeSaltoIsCheeredButNotOneThroughAHoopOrOntoThePodium)
{
    World empty{level(30.0, 2.0)};
    Player free_player{empty};
    free_player.stand_up();
    free_player.run(0.5, "a");
    free_player.jump("a");
    free_player.run(2.0, "a");
    EXPECT_EQ(count_of(free_player, EventKind::SaltoDone), 1);
    EXPECT_EQ(count_of(free_player, EventKind::FreeTrick), 1);

    World hoop{level_with_hoop(14.0)};
    Player hoop_player{hoop};
    jump_on_the_call(hoop_player);
    EXPECT_TRUE(hoop_player.saw(EventKind::SaltoDone));
    EXPECT_FALSE(hoop_player.saw(EventKind::FreeTrick));

    World podium{level_with_podium()};
    Player podium_player{podium};
    jump_on_the_call(podium_player);
    EXPECT_TRUE(podium.finished());
    EXPECT_FALSE(podium_player.saw(EventKind::FreeTrick));
}

// Owner (2026-12-21, CEL-00132): a cheer that would still sound at the "Alle-op!" is left out.
TEST(World, NoCheerRightBeforeTheAlleOp)
{
    const auto cheers = [](double hoop_x)
    {
        World world{level_with_hoop(hoop_x)};
        Player player{world};
        player.stand_up();
        player.run(0.5, "a");
        player.jump("a");
        player.run(1.0, "a");
        EXPECT_EQ(count_of(player, EventKind::SaltoDone), 1);
        return count_of(player, EventKind::FreeTrick);
    };
    EXPECT_EQ(cheers(20.0), 1);
    EXPECT_EQ(cheers(9.0), 0);
}

// Owner (2026-12-19, CEL-00128): the voice is a hint, so following it finishes every level,
// one "Alle-op!" for every object. The mice have their own squeak (below).
TEST(Assets, JumpingOnTheAlleOpFinishesEveryLevel)
{
    const auto dir = std::filesystem::path{CE_ASSETS_DIR} / "minigames" / "circus" / "levels";
    const auto campaign = ce::core::circus::load_campaign(dir / "campaign.txt");
    for (const auto& path : campaign.levels)
    {
        SCOPED_TRACE(path.string());
        const LevelData data = ce::core::circus::load_level(path);
        if (has_mice(data) || data.clown || data.street())
        {
            continue;
        }
        World world{data};
        Player player{world};
        jump_on_the_call(player);
        EXPECT_TRUE(world.finished());
        EXPECT_EQ(count_of(player, EventKind::TrickCall), static_cast<long>(data.objects.size()));
        EXPECT_FALSE(player.saw(EventKind::HoopTouched));
    }
}

namespace
{

using ce::core::circus::Mice;
using ce::core::circus::PackState;

LevelData level_with_mice(double x)
{
    LevelData data = level(40.0, 2.0);
    data.objects.push_back(Mice{x});
    return data;
}

bool has_mice(const LevelData& data)
{
    return std::any_of(data.objects.begin(), data.objects.end(),
                       [](const auto& object) { return std::holds_alternative<Mice>(object); });
}

// Is a running pack so close that a salto backward started now lets it run under?
bool mice_due(const World& world)
{
    const double air = world.tunables().air_time();
    for (const auto& pack : world.mice())
    {
        if (pack.state != PackState::Running)
        {
            continue;
        }
        const double middle = pack.front - Mice::length / 2.0;
        if ((world.elephant().x - middle) / pack.speed <= air / 2.0 + 2.0 * dt)
        {
            return true;
        }
    }
    return false;
}

// Jumps on every "Alle-op!" and does the salto backward when a pack is right behind. With
// `empty_after` set, also does one salto backward on the empty floor right after landing
// from that hoop (the hidden trick of level 4).
void follow_the_voice_and_the_squeak(Player& player, long empty_after = -1,
                                     bool until_clown_falls = false, long until_mice = 0,
                                     long until_hoops = 0)
{
    World& world = player.world;
    if (world.elephant().state == ElephantState::Standing ||
        world.elephant().state == ElephantState::Rising)
    {
        player.stand_up();
    }
    const int wait = steps_in(world.tunables().call_lead - 2.0 * dt);
    long calls = 0;
    int countdown = -1;
    bool empty_done = false;
    for (int i = 0; i < 40000 && !world.failed() && !world.finished(); ++i)
    {
        if ((until_clown_falls && world.fight()->down) ||
            (until_mice > 0 && count_of(player, EventKind::MicePassed) >= until_mice) ||
            (until_hoops > 0 && count_of(player, EventKind::HoopPassed) >= until_hoops))
        {
            return;
        }
        if (world.elephant().state == ElephantState::Fallen)
        {
            // Up again after a lost heart: a fresh press of A.
            player.run(dt, "");
            player.stand_up();
            countdown = -1;
            calls = count_of(player, EventKind::TrickCall);
        }
        player.run(dt, "a");
        if (count_of(player, EventKind::TrickCall) > calls)
        {
            calls = count_of(player, EventKind::TrickCall);
            countdown = wait;
        }
        const bool walking = world.elephant().state == ElephantState::Walking;
        if (countdown >= 0 && --countdown < 0)
        {
            player.jump("a");
        }
        else if (walking && !empty_done && count_of(player, EventKind::HoopPassed) == empty_after)
        {
            empty_done = true;
            backward_salto(world, player);
        }
        else if (walking && mice_due(world))
        {
            backward_salto(world, player);
        }
    }
}

void fell_the_clown(Player& player)
{
    follow_the_voice_and_the_squeak(player, -1, true);
}

} // namespace

TEST(World, MiceSetOffWhenTheElephantWalksPastTheirPlace)
{
    World world{level_with_mice(8.0)};
    Player player{world};
    player.stand_up();
    while (world.elephant().x < 7.9)
    {
        player.run(dt, "a");
    }
    EXPECT_FALSE(player.saw(EventKind::MiceRun));
    EXPECT_EQ(world.mice().front().state, PackState::Waiting);
    player.run(0.1, "a");
    EXPECT_EQ(count_of(player, EventKind::MiceRun), 1);
    EXPECT_EQ(world.mice().front().state, PackState::Running);
    EXPECT_NEAR(world.mice().front().front, world.elephant().x - Mice::default_behind, 0.5);
}

TEST(World, MiceKnockAWalkingElephantDown)
{
    World world{level_with_mice(8.0)};
    Player player{world};
    player.stand_up();
    player.run(5.0, "a");
    EXPECT_TRUE(player.saw(EventKind::MiceHit));
    EXPECT_TRUE(world.failed());
    EXPECT_FALSE(player.saw(EventKind::MicePassed));
}

// Owner (2026-12-24, CEL-00057): only the salto backward gets over the mice.
TEST(World, TheSaltoBackwardLetsTheMiceRunUnder)
{
    World world{level_with_mice(8.0)};
    Player player{world};
    follow_the_voice_and_the_squeak(player);
    EXPECT_TRUE(world.finished());
    EXPECT_TRUE(player.saw(EventKind::MicePassed));
    EXPECT_FALSE(player.saw(EventKind::MiceHit));
    // The pack counts as an object jumped over: no "free trick" cheer.
    EXPECT_TRUE(player.saw(EventKind::SaltoDone));
    EXPECT_FALSE(player.saw(EventKind::FreeTrick));
    EXPECT_EQ(world.mice().front().state, PackState::Gone);
}

TEST(World, NoSaltoForwardGetsOverTheMice)
{
    for (double ahead = 0.0; ahead <= 1.5; ahead += 0.05)
    {
        SCOPED_TRACE(ahead);
        World world{level_with_mice(8.0)};
        Player player{world};
        player.stand_up();
        while (!world.failed() && !mice_due(world))
        {
            player.run(dt, "a");
        }
        player.run(ahead, "a");
        player.jump("a");
        player.run(3.0, "a");
        EXPECT_TRUE(player.saw(EventKind::MiceHit));
    }
}

TEST(Assets, LevelFourHidesATrickBeforeTheLastMice)
{
    const auto dir = std::filesystem::path{CE_ASSETS_DIR} / "minigames" / "circus" / "levels";
    const LevelData data = ce::core::circus::load_level(dir / "level_04.txt");
    ASSERT_TRUE(has_mice(data));

    World plain{data};
    Player plain_player{plain};
    follow_the_voice_and_the_squeak(plain_player);
    EXPECT_TRUE(plain_player.saw(EventKind::MiceHit));
    EXPECT_EQ(count_of(plain_player, EventKind::MicePassed), 2);
    EXPECT_EQ(count_of(plain_player, EventKind::HoopPassed), 10);

    World tricky{data};
    Player tricky_player{tricky};
    follow_the_voice_and_the_squeak(tricky_player, 9);
    EXPECT_TRUE(tricky.finished());
    EXPECT_EQ(count_of(tricky_player, EventKind::MicePassed), 3);
    EXPECT_FALSE(tricky_player.saw(EventKind::HoopTouched));
}

namespace
{

using ce::core::circus::Clown;
using ce::core::circus::ClownStage;

// The fight on a short floor: one throw 8 m ahead and the mice at 12 m, for every stage.
LevelData level_with_clown(int stages)
{
    LevelData data = level(400.0, 2.0);
    Clown clown;
    for (int i = 0; i < stages; ++i)
    {
        ClownStage stage;
        stage.throws = {8.0};
        stage.mice = Mice{12.0};
        clown.stages.push_back(stage);
    }
    data.clown = clown;
    return data;
}

LevelData level_five()
{
    const auto dir = std::filesystem::path{CE_ASSETS_DIR} / "minigames" / "circus" / "levels";
    return ce::core::circus::load_level(dir / "level_05.txt");
}

} // namespace

TEST(World, TheClownThrowsWhenTheElephantIsInHisReach)
{
    World world{level_with_clown(1)};
    ASSERT_TRUE(world.fight());
    ASSERT_EQ(world.hoops().size(), 1u);
    const double hoop = world.hoops().front().x;
    const double reach = world.level().clown->reach;
    Player player{world};
    player.stand_up();
    while (world.elephant().x < hoop - reach - 0.5)
    {
        player.run(dt, "a");
    }
    EXPECT_FALSE(player.saw(EventKind::ClownThrow));
    player.run(0.5, "a");
    EXPECT_EQ(count_of(player, EventKind::ClownThrow), 1);
    EXPECT_EQ(world.fight()->thrown, 1u);
    EXPECT_GT(world.fight()->x, world.elephant().x);
}

// Owner (2026-12-26, CEL-00150): after a lost heart nothing on the screen changes until A.
TEST(World, AfterALostHeartTheElephantLiesUntilAIsPressed)
{
    World world{level_with_clown(2)};
    Player player{world};
    player.stand_up();
    player.run(1.0, "a");
    player.run(world.tunables().fall_grace + 2.0 * dt, ""); // let go of A: down
    EXPECT_TRUE(player.saw(EventKind::HeartLost));
    EXPECT_EQ(world.fight()->hearts, 2);
    EXPECT_FALSE(world.failed());

    const double x = world.elephant().x;
    player.run(5.0, "");
    EXPECT_EQ(world.elephant().state, ElephantState::Fallen);
    EXPECT_DOUBLE_EQ(world.elephant().x, x);

    player.stand_up();
    EXPECT_EQ(world.elephant().state, ElephantState::Walking);
    EXPECT_NEAR(world.elephant().x, x, 0.1);
    ASSERT_EQ(world.mice().size(), 1u);
    EXPECT_EQ(world.mice().front().state, PackState::Waiting);

    for (int heart = 0; heart < 2; ++heart)
    {
        player.run(0.5, "a");
        player.run(world.tunables().fall_grace + 2.0 * dt, "");
        player.run(dt, "a");
    }
    EXPECT_EQ(world.fight()->hearts, 0);
    EXPECT_TRUE(world.failed());
}

// Owner (2026-12-26, CEL-00150): "passed four and fell at the fifth - get up, five again, and
// then the mice"; what has been thrown stays on the floor.
TEST(World, AfterALostHeartAllTheThrowsOfTheStageAreToDoAgain)
{
    LevelData data = level_with_clown(1);
    data.clown->stages[0].throws = {8.0, 14.0, 20.0};
    data.clown->stages[0].mice = Mice{21.0};
    World world{data};
    Player player{world};
    player.stand_up();
    const double second = world.hoops()[1].x;
    const int wait = steps_in(world.tunables().call_lead - 2.0 * dt);
    while (!player.saw(EventKind::TrickCall))
    {
        player.run(dt, "a");
    }
    player.run(wait * dt, "a");
    player.jump("a");
    while (world.elephant().state != ElephantState::Fallen) // walks into the second one
    {
        player.run(dt, "a");
    }
    EXPECT_TRUE(player.saw(EventKind::HoopTouched));
    player.run(1.0, "");
    player.run(dt, "a");
    ASSERT_EQ(world.hoops().size(), 5u); // two on the floor, three to do
    EXPECT_DOUBLE_EQ(world.hoops()[1].x, second);
    EXPECT_EQ(world.fight()->first_throw, 2u);
    EXPECT_GT(world.hoops()[2].x, world.elephant().x + 4.0);
    EXPECT_NEAR(world.mice().back().mice.x, world.hoops()[4].x + 1.0, 1e-9);

    follow_the_voice_and_the_squeak(player);
    EXPECT_TRUE(world.finished());
    EXPECT_EQ(count_of(player, EventKind::HeartLost), 1);
    EXPECT_EQ(count_of(player, EventKind::HoopPassed), 4);
}

TEST(World, AThrowStillAheadOfTheFallenElephantIsTheFirstOneAgain)
{
    LevelData data = level_with_clown(1);
    data.clown->stages[0].throws = {8.0, 14.0};
    data.clown->stages[0].mice = Mice{15.0};
    World world{data};
    Player player{world};
    player.stand_up();
    const double first = world.hoops().front().x;
    while (!player.saw(EventKind::ClownThrow))
    {
        player.run(dt, "a");
    }
    player.run(world.tunables().fall_grace + 2.0 * dt, "");
    ASSERT_EQ(world.elephant().state, ElephantState::Fallen);
    player.run(dt, "a");
    ASSERT_EQ(world.hoops().size(), 2u);
    EXPECT_DOUBLE_EQ(world.hoops()[0].x, first);
    EXPECT_DOUBLE_EQ(world.hoops()[1].x, first + 6.0);
    EXPECT_EQ(world.fight()->thrown, 1u);
}

TEST(World, MiceThatHitTheElephantRunOnAndHitNobody)
{
    World world{level_with_clown(1)};
    Player player{world};
    player.stand_up();
    const int wait = steps_in(world.tunables().call_lead - 2.0 * dt);
    while (!player.saw(EventKind::TrickCall))
    {
        player.run(dt, "a");
    }
    player.run(wait * dt, "a");
    player.jump("a");
    while (world.elephant().state != ElephantState::Fallen)
    {
        player.run(dt, "a");
    }
    EXPECT_TRUE(player.saw(EventKind::MiceHit));
    const double front = world.mice().front().front;
    player.run(3.0, "");
    EXPECT_GT(world.mice().front().front, front + 10.0);
    player.stand_up();
    player.run(0.5, "a");
    EXPECT_FALSE(player.saw(EventKind::ClownHit));
}

TEST(World, EveryPackOfMiceHitsALegAndTheLastOneFellsTheClown)
{
    World world{level_with_clown(2)};
    Player player{world};
    follow_the_voice_and_the_squeak(player);
    EXPECT_EQ(count_of(player, EventKind::ClownHit), 2);
    EXPECT_EQ(count_of(player, EventKind::ClownFell), 1);
    EXPECT_EQ(world.fight()->legs, 2);
    EXPECT_TRUE(world.fight()->down);
    ASSERT_TRUE(world.podium());
    EXPECT_TRUE(world.finished());
    EXPECT_FALSE(player.saw(EventKind::HeartLost));
    EXPECT_DOUBLE_EQ(world.elephant().y, Clown::lying_height);
    EXPECT_NEAR(world.elephant().x, world.podium()->x, 0.4);
}

// Owner (2026-12-26, CEL-00153): when the clown is down, a salto from anywhere before him ends
// right on his belly.
TEST(World, AnySaltoLandsOnTheBellyOfTheLyingClown)
{
    for (const double way : {7.5, 6.0, 4.5, 3.0, 2.0, 1.8})
    {
        World world{level_with_clown(1)};
        Player player{world};
        fell_the_clown(player);
        ASSERT_TRUE(world.podium()) << way;
        for (int i = 0; i < 1000 && world.podium()->x - world.elephant().x > way; ++i)
        {
            player.run(dt, "a");
        }
        player.jump("a");
        player.run(1.5, "a");
        EXPECT_TRUE(world.finished()) << way;
        EXPECT_FALSE(player.saw(EventKind::HeartLost)) << way;
        EXPECT_NEAR(world.elephant().x, world.podium()->x, 0.1) << way;
        EXPECT_DOUBLE_EQ(world.elephant().y, Clown::lying_height) << way;
    }
}

// Owner (2026-12-26, CEL-00155): no hurry - the elephant waits at the clown's shoes.
TEST(World, TheElephantWaitsAtTheLyingClownForTheJump)
{
    World world{level_with_clown(1)};
    Player player{world};
    fell_the_clown(player);
    const double clown = world.podium()->x;
    player.run(10.0, "a");
    EXPECT_FALSE(player.saw(EventKind::HeartLost));
    EXPECT_NEAR(world.elephant().x,
                clown - Clown::lying_feet - ce::core::circus::Elephant::body_radius, 1e-6);
    player.jump("a");
    player.run(1.0, "a");
    EXPECT_TRUE(world.finished());
    EXPECT_NEAR(world.elephant().x, clown, 0.1);
}

// CEL-00161: "Alle-op!" comes once the elephant walks and is at his shoes, at any speed, and again
// after a fall there - but not while it is still getting up.
TEST(World, TheCallAtTheLyingClownComesAtHisShoes)
{
    for (const double speed : {3.0, 4.5, 6.0, 9.0})
    {
        SCOPED_TRACE(speed);
        World world{level_with_clown(1)};
        Player player{world};
        fell_the_clown(player);
        Tunables tunables = world.tunables();
        tunables.walk_speed = speed;
        world.set_tunables(tunables);
        const double shoes =
            world.podium()->x - Clown::lying_feet - ce::core::circus::Elephant::body_radius;
        player.events.clear();
        while (!player.saw(EventKind::TrickCall) && world.elephant().x < shoes)
        {
            player.run(dt, "a");
        }
        ASSERT_TRUE(player.saw(EventKind::TrickCall));
        EXPECT_NEAR(world.elephant().x, shoes - speed * tunables.call_lead, speed * dt * 1.5);
        player.run(3.0, "a");
        EXPECT_EQ(count_of(player, EventKind::TrickCall), 1);

        player.run(tunables.fall_grace + 2.0 * dt, "");
        ASSERT_EQ(world.elephant().state, ElephantState::Fallen);
        player.run(dt, "a");
        while (world.elephant().state == ElephantState::Rising)
        {
            EXPECT_EQ(count_of(player, EventKind::TrickCall), 1);
            player.run(dt, "a");
        }
        player.run(0.5, "a");
        EXPECT_EQ(count_of(player, EventKind::TrickCall), 2);
    }
}

TEST(World, AfterAFallAtTheLyingClownHeStaysWhereHeIs)
{
    World world{level_with_clown(1)};
    Player player{world};
    fell_the_clown(player);
    const double clown = world.podium()->x;
    player.run(4.0, "a");
    player.run(world.tunables().fall_grace + 2.0 * dt, "");
    ASSERT_EQ(world.elephant().state, ElephantState::Fallen);
    player.stand_up();
    EXPECT_DOUBLE_EQ(world.podium()->x, clown);
    player.jump("a");
    player.run(1.0, "a");
    EXPECT_TRUE(world.finished());
}

TEST(World, TheBellyIsReachedWithAnyJumpHeightOfTheConfig)
{
    for (const double height : {0.8, 1.0, 1.1, 1.2, 1.25, 1.3, 2.0})
    {
        for (const double speed : {3.0, 4.5, 6.0})
        {
            SCOPED_TRACE(testing::Message() << height << " m, " << speed << " m/s");
            World world{level_with_clown(1)};
            Player player{world};
            fell_the_clown(player);
            Tunables tunables = world.tunables();
            tunables.jump_height = height;
            tunables.walk_speed = speed;
            world.set_tunables(tunables);
            player.run(4.0, "a");
            player.jump("a");
            player.run(1.5, "a");
            EXPECT_TRUE(world.finished());
            EXPECT_FALSE(player.saw(EventKind::HeartLost));
        }
    }
}

// Owner (2026-12-26): the mice ran past the third time - he just falls, and that is all: only the
// jump onto him is left, whatever he has thrown before.
TEST(World, NothingIsLeftToJumpWhenTheClownFalls)
{
    long thrown = 0;
    for (const double last : {21.0, 22.0, 23.0})
    {
        SCOPED_TRACE(last);
        LevelData data = level_with_clown(1);
        data.clown->stages[0].throws = {8.0, last};
        Tunables tunables;
        tunables.walk_speed = 4.65;
        World world{data, tunables};
        Player player{world};
        fell_the_clown(player);
        thrown += count_of(player, EventKind::ClownThrow) - 1;
        for (const auto& hoop : world.hoops())
        {
            EXPECT_LT(hoop.x, world.elephant().x);
        }
        player.run(5.0, "a");
        EXPECT_FALSE(player.saw(EventKind::HeartLost));
        player.jump("a");
        player.run(1.5, "a");
        EXPECT_TRUE(world.finished());
    }
    // Thrown before the mice were jumped, still ahead when he fell; nothing is thrown after that.
    EXPECT_GE(thrown, 1);
    EXPECT_LT(thrown, 3);
}

// Owner (2026-12-26): "jumped the mice well" is enough - they hit the clown even when the
// elephant falls right after.
TEST(World, MiceJumpedWellHitTheClownThoughTheElephantFalls)
{
    for (const double lying : {0.05, 5.0})
    {
        SCOPED_TRACE(lying);
        World world{level_with_clown(2)};
        Player player{world};
        follow_the_voice_and_the_squeak(player, -1, false, 1);
        ASSERT_TRUE(player.saw(EventKind::MicePassed));
        ASSERT_FALSE(player.saw(EventKind::ClownHit));
        for (int i = 0; i < 200 && world.elephant().state != ElephantState::Fallen; ++i)
        {
            player.run(dt, "");
        }
        player.run(lying, "");
        player.stand_up();
        player.run(1.0, "a");
        EXPECT_EQ(count_of(player, EventKind::ClownHit), 1);
        EXPECT_EQ(world.fight()->stage, 1u);
        EXPECT_EQ(world.fight()->hearts, 2);
        follow_the_voice_and_the_squeak(player);
        EXPECT_TRUE(world.finished());
        EXPECT_EQ(count_of(player, EventKind::ClownHit), 2);
    }
}

// Only a config changed in the middle of the leap can end it on the floor: one fall, one heart,
// and he crawls away for another try.
TEST(World, AfterAFallOnTheLyingClownHeCrawlsAway)
{
    World world{level_with_clown(1)};
    Player player{world};
    fell_the_clown(player);
    player.run(5.0, "a");
    player.jump("a");
    const Tunables usual = world.tunables();
    Tunables heavy = usual;
    heavy.gravity = usual.gravity * 1.5;
    world.set_tunables(heavy);
    player.run(1.0, "a");
    ASSERT_EQ(count_of(player, EventKind::HeartLost), 1);
    world.set_tunables(usual);
    player.run(dt, "");
    player.stand_up();
    EXPECT_NEAR(world.podium()->x - world.elephant().x, world.level().clown->ahead, 0.5);
    player.run(5.0, "a");
    player.jump("a");
    player.run(1.5, "a");
    EXPECT_TRUE(world.finished());
    EXPECT_EQ(count_of(player, EventKind::HeartLost), 1);
}

TEST(World, TheThrownThingLandsWhileTheElephantLiesWithoutHearts)
{
    LevelData data = level_with_clown(1);
    data.clown->hearts = 1;
    World world{data};
    Player player{world};
    player.stand_up();
    player.run(world.tunables().fall_grace + 1.0, "");
    ASSERT_TRUE(world.failed());
    EXPECT_GT(world.fight()->down_for, 0.5);
}

TEST(World, AfterALostHeartTheStageStartsWithItsOwnSpeed)
{
    LevelData data = level_with_clown(1);
    data.speed_up = 0.5;
    World world{data};
    Player player{world};
    follow_the_voice_and_the_squeak(player, -1, false, 0, 1);
    ASSERT_EQ(world.speed_ups(), 1);
    player.run(2.0, "");
    ASSERT_EQ(world.elephant().state, ElephantState::Fallen);
    player.stand_up();
    EXPECT_EQ(world.speed_ups(), 0);
}

TEST(World, ASaltoBackwardAtTheLyingClownIsAJumpInPlace)
{
    World world{level_with_clown(1)};
    Player player{world};
    fell_the_clown(player);
    player.run(4.0, "a");
    const double x = world.elephant().x;
    backward_salto(world, player);
    player.run(1.0, "a");
    EXPECT_FALSE(player.saw(EventKind::HeartLost));
    EXPECT_DOUBLE_EQ(world.elephant().x, x);
    player.jump("a");
    player.run(1.0, "a");
    EXPECT_TRUE(world.finished());
}

TEST(World, NoFinishOnTheFloorInTheFight)
{
    LevelData data = level_with_clown(1);
    data.length = 10.0;
    data.clown->stages[0].throws = {30.0};
    data.clown->stages[0].mice.x = 40.0;
    World world{data};
    Player player{world};
    player.stand_up();
    for (int i = 0; i < 2000 && world.elephant().x < 10.5; ++i)
    {
        player.run(dt, "a");
    }
    EXPECT_GT(world.elephant().x, 10.0);
    EXPECT_FALSE(world.finished());
}

// Owner (2026-12-24, CEL-00138): 3, 5 and 7 throws, mice after each stage, the hidden trick
// before the last mice.
TEST(Assets, LevelFiveIsTheFightWithTheTrickBeforeTheLastMice)
{
    const LevelData data = level_five();
    ASSERT_TRUE(data.clown);
    ASSERT_EQ(data.clown->stages.size(), 3u);
    EXPECT_EQ(data.clown->stages[0].throws.size(), 3u);
    EXPECT_EQ(data.clown->stages[1].throws.size(), 5u);
    // The eighth is for those who miss the trick.
    EXPECT_EQ(data.clown->stages[2].throws.size(), 8u);

    World plain{data};
    Player plain_player{plain};
    follow_the_voice_and_the_squeak(plain_player);
    EXPECT_TRUE(plain_player.saw(EventKind::MiceHit));
    EXPECT_TRUE(plain_player.saw(EventKind::HeartLost));
    EXPECT_EQ(count_of(plain_player, EventKind::ClownHit), 2);
    EXPECT_FALSE(plain.finished());

    World tricky{data};
    Player tricky_player{tricky};
    follow_the_voice_and_the_squeak(tricky_player, 15);
    EXPECT_TRUE(tricky.finished());
    EXPECT_EQ(count_of(tricky_player, EventKind::ClownHit), 3);
    EXPECT_EQ(count_of(tricky_player, EventKind::ClownThrow), 15);
    EXPECT_FALSE(tricky_player.saw(EventKind::HeartLost));
    EXPECT_FALSE(tricky_player.saw(EventKind::HoopTouched));
}
