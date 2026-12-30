#include "core/input/input_frame.hpp"
#include "core/minigames/circus/game/game.hpp"
#include "core/minigames/circus/level/level.hpp"
#include "core/minigames/circus/world/world.hpp"
#include "core/minigames/street/street.hpp"
#include "core/text/kv_file.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using ce::core::ButtonsDown;
using ce::core::GameButton;
using ce::core::InputTracker;
using ce::core::KvError;
using ce::core::parse_kv;
using ce::core::circus::Campaign;
using ce::core::circus::ElephantState;
using ce::core::circus::Event;
using ce::core::circus::EventKind;
using ce::core::circus::far_lane;
using ce::core::circus::Food;
using ce::core::circus::Game;
using ce::core::circus::GamePhase;
using ce::core::circus::LevelData;
using ce::core::circus::Mice;
using ce::core::circus::MicePack;
using ce::core::circus::middle_lane;
using ce::core::circus::near_lane;
using ce::core::circus::PackState;
using ce::core::circus::Rules;
using ce::core::circus::Tunables;
using ce::core::circus::World;

namespace
{

constexpr double dt = 1.0 / 120.0;

LevelData street(std::vector<Food> foods, double length = 40.0)
{
    LevelData level;
    level.location = "street";
    level.length = length;
    level.start_x = 2.0;
    for (Food& food : foods)
    {
        level.objects.emplace_back(std::move(food));
    }
    return level;
}

// The street played with whole buttons: hold() for a while, tap() on top of what is held.
class Walk
{
public:
    explicit Walk(LevelData level, Tunables tunables = {})
        : world{std::move(level), tunables}
    {
    }

    void hold(std::initializer_list<GameButton> buttons, double seconds)
    {
        for (double t = 0.0; t < seconds; t += dt)
        {
            step(buttons);
        }
    }
    void step(std::initializer_list<GameButton> buttons)
    {
        ButtonsDown down{};
        for (const GameButton button : buttons)
        {
            down[static_cast<std::size_t>(button)] = true;
        }
        for (const Event& event : world.step(tracker_.next(down), dt))
        {
            events.push_back(event.kind);
            points += Rules::points(event, world.tunables());
        }
    }
    void walk_to(double x)
    {
        for (int i = 0; i < 100000 && world.elephant().x < x && !world.finished(); ++i)
        {
            step({GameButton::A});
        }
    }
    // The same, with the salto backward over the mice that run on every lane.
    void walk_over_mice_to(double x)
    {
        for (int i = 0; i < 100000 && world.elephant().x < x && !world.finished(); ++i)
        {
            if (mice_are_close(mice_late))
            {
                salto_backward();
            }
            step({GameButton::A});
        }
    }
    // Walks on and takes off so that the top of the jump is right at x, or `late` seconds after it.
    void jump_for(double x, double late)
    {
        for (int i = 0;
             i < 100000 && !world.finished() &&
             world.elephant().x + world.speed() * (world.tunables().air_time() / 2.0 - late) < x;
             ++i)
        {
            if (mice_are_close(mice_late))
            {
                salto_backward();
            }
            step({GameButton::A});
        }
        salto();
    }
    // The best moment to take off, `late` seconds after it.
    bool mice_are_close(double late) const
    {
        const Tunables& tunables = world.tunables();
        return world.elephant().state == ElephantState::Walking &&
               std::ranges::any_of(world.mice(),
                                   [&](const MicePack& pack)
                                   {
                                       // Under the elephant with their middle at the top of the
                                       // jump.
                                       const double way = pack.speed * tunables.air_time() / 2.0;
                                       const double middle = pack.front - Mice::length / 2.0;
                                       return pack.state == PackState::Running && !pack.mice.lane &&
                                              middle >=
                                                  world.elephant().x - way + late * pack.mice.gain;
                                   });
    }
    void salto_backward()
    {
        step({GameButton::A, GameButton::B});
        step({GameButton::A, GameButton::X});
    }
    void salto()
    {
        step({GameButton::A, GameButton::X});
        step({GameButton::A, GameButton::B});
    }
    void tap(GameButton button)
    {
        step({GameButton::A, button});
        step({GameButton::A});
    }
    auto count(EventKind kind) const
    {
        return std::ranges::count(events, kind);
    }

    World world;
    std::vector<EventKind> events;
    int points = 0;
    double mice_late = 0.0; // how late the salto over the mice is, seconds

private:
    InputTracker tracker_;
};

} // namespace

TEST(Street, FoodOnTheLaneIsEatenByWalkingOverIt)
{
    Walk walk{street({Food{8.0, middle_lane}, Food{12.0, far_lane}, Food{16.0, near_lane}})};
    walk.walk_to(20.0);
    EXPECT_EQ(walk.count(EventKind::FoodEaten), 1);
    EXPECT_TRUE(walk.world.snacks()[0].eaten);
    EXPECT_FALSE(walk.world.snacks()[1].eaten);
    EXPECT_FALSE(walk.world.snacks()[2].eaten);
    EXPECT_EQ(walk.points, 5);
}

TEST(Street, HangingFoodNeedsAJump)
{
    Walk under{street({Food{10.0, middle_lane, true}})};
    under.walk_to(15.0);
    EXPECT_EQ(under.count(EventKind::FoodEaten), 0);

    // Not an exact jump only: up to a third of a second too early or too late is fine.
    const Tunables tunables;
    const double exact = 10.0 - tunables.walk_speed * tunables.air_time() / 2.0;
    for (const double miss : {-0.3, -0.15, 0.0, 0.15, 0.3})
    {
        Walk walk{street({Food{10.0, middle_lane, true}})};
        walk.walk_to(exact + miss * tunables.walk_speed);
        walk.salto();
        walk.hold({GameButton::A}, 1.5);
        EXPECT_EQ(walk.count(EventKind::FoodEaten), 1) << miss;
    }
}

TEST(Street, HangingFoodIsInReachWhateverTheJumpOfTheConfig)
{
    for (const double jump : {0.5, 1.3, 3.0})
    {
        Tunables tunables;
        tunables.jump_height = jump;
        Walk walk{street({Food{12.0, middle_lane, true}}), tunables};
        walk.walk_to(12.0 - tunables.walk_speed * tunables.air_time() / 2.0);
        EXPECT_EQ(walk.count(EventKind::FoodEaten), 0) << jump;
        Walk under{street({Food{12.0, middle_lane, true}}), tunables};
        under.walk_to(16.0);
        EXPECT_EQ(under.count(EventKind::FoodEaten), 0) << jump;
        walk.salto();
        walk.hold({GameButton::A}, 2.0);
        EXPECT_EQ(walk.count(EventKind::FoodEaten), 1) << jump;
    }
}

TEST(Street, UpAndDownStepBetweenTheLanes)
{
    Walk walk{street({}, 200.0)};
    walk.walk_to(4.0);
    walk.tap(GameButton::Up);
    EXPECT_GT(walk.world.elephant().across, 0.0);
    EXPECT_LT(walk.world.elephant().across, 1.0);
    walk.hold({GameButton::A}, 0.5);
    EXPECT_DOUBLE_EQ(walk.world.elephant().across, far_lane);
    walk.tap(GameButton::Up); // there is no lane farther
    walk.hold({GameButton::A}, 0.5);
    EXPECT_DOUBLE_EQ(walk.world.elephant().across, far_lane);
    walk.tap(GameButton::Down);
    walk.tap(GameButton::Down);
    walk.hold({GameButton::A}, 1.0);
    EXPECT_DOUBLE_EQ(walk.world.elephant().across, near_lane);
}

TEST(Street, ALaneIsChangedInAJumpToo)
{
    Walk walk{street({}, 200.0)};
    walk.walk_to(4.0);
    walk.salto();
    walk.tap(GameButton::Down);
    ASSERT_EQ(walk.world.elephant().state, ElephantState::Jumping);
    walk.hold({GameButton::A}, 1.0);
    EXPECT_DOUBLE_EQ(walk.world.elephant().across, near_lane);
}

TEST(Street, WithoutTheElephantOnItsFeetLanesDoNotChange)
{
    Walk walk{street({})};
    walk.step({GameButton::Up});
    walk.hold({}, 0.5);
    EXPECT_DOUBLE_EQ(walk.world.elephant().across, middle_lane);
}

TEST(Street, NothingIsLostWithoutA)
{
    Walk walk{street({Food{20.0, middle_lane}})};
    walk.walk_to(6.0);
    walk.hold({}, 3.0);
    EXPECT_FALSE(walk.world.failed());
    EXPECT_EQ(walk.world.elephant().state, ElephantState::Standing);
    const double x = walk.world.elephant().x;
    walk.hold({}, 1.0);
    EXPECT_DOUBLE_EQ(walk.world.elephant().x, x);
    walk.walk_to(25.0);
    EXPECT_EQ(walk.count(EventKind::FoodEaten), 1);
    EXPECT_EQ(walk.count(EventKind::Fell), 0);
}

TEST(Street, ASaltoAloneBringsNoPoints)
{
    Walk walk{street({}, 200.0)};
    walk.walk_to(4.0);
    walk.salto();
    walk.hold({GameButton::A}, 1.5);
    EXPECT_EQ(walk.count(EventKind::Landed), 1);
    EXPECT_EQ(walk.points, 0);
}

TEST(Street, TheEndOfTheStreetFinishesTheLevelOnTheFloor)
{
    Walk walk{street({}, 12.0)};
    walk.walk_to(11.5);
    walk.salto(); // over the end in the air
    for (int i = 0; i < 240; ++i)
    {
        walk.step({GameButton::A});
    }
    EXPECT_TRUE(walk.world.finished());
    EXPECT_EQ(walk.count(EventKind::LevelFinished), 1);
    EXPECT_DOUBLE_EQ(walk.world.elephant().y, 0.0);
}

TEST(Street, TheStepToTheLaneIsFinishedAfterTheEnd)
{
    Walk walk{street({}, 12.0)};
    walk.walk_to(11.7);
    walk.tap(GameButton::Down);
    walk.hold({GameButton::A}, 1.0);
    ASSERT_TRUE(walk.world.finished());
    EXPECT_DOUBLE_EQ(walk.world.elephant().across, near_lane);
}

// The points of the food join the total at the end of the street and beat the record.
TEST(Street, ThePointsOfTheFoodCount)
{
    Campaign campaign;
    campaign.levels.push_back("street");
    Game game{campaign,
              [](const std::filesystem::path&)
              {
                  return street({Food{6.0, middle_lane}, Food{9.0, middle_lane}}, 12.0);
              },
              Tunables{}, 7};
    InputTracker tracker;
    ButtonsDown a{};
    a[static_cast<std::size_t>(GameButton::A)] = true;
    int most = 0;
    for (int i = 0; i < 1200 && game.phase() == GamePhase::Playing; ++i)
    {
        most = std::max(most, game.level_score());
        game.step(tracker.next(a), dt);
    }
    EXPECT_EQ(game.phase(), GamePhase::CampaignComplete);
    EXPECT_EQ(most, 10);
    EXPECT_EQ(game.score(), 10);
    EXPECT_TRUE(game.record_beaten());
}

TEST(Street, FoodIsOnlyForTheStreetAndNothingElseIsThere)
{
    using ce::core::circus::parse_level;
    const std::string street_level = "[level]\nlocation = street\nlength = 50\n";
    const std::string arena = "[level]\nlocation = arena\nlength = 50\n";
    const LevelData level = parse_level(
        parse_kv(street_level + "[food]\nx = 9\nlane = far\nhangs = yes\nlook = burger\n"));
    const Food& food = std::get<Food>(level.objects.at(0));
    EXPECT_EQ(food.lane, far_lane);
    EXPECT_TRUE(food.hangs);
    EXPECT_EQ(food.look, "burger");
    EXPECT_THROW(parse_level(parse_kv(arena + "[food]\nx = 9\n")), KvError);
    EXPECT_THROW(parse_level(parse_kv(street_level + "[hoop]\nx = 9\n")), KvError);
    EXPECT_THROW(parse_level(parse_kv(street_level + "[podium]\nx = 9\n")), KvError);
    EXPECT_THROW(parse_level(parse_kv(street_level + "[food]\nx = 9\nlane = left\n")), KvError);
    EXPECT_THROW(parse_level(parse_kv(street_level + "[food]\nx = 9\nlook = soup\n")), KvError);
}

namespace
{

LevelData street_with_mice(std::optional<int> lane)
{
    LevelData level = street({}, 60.0);
    Mice mice;
    mice.x = 8.0;
    mice.lane = lane;
    level.objects.emplace_back(mice);
    return level;
}

} // namespace

TEST(Street, MiceOfALaneRunPastWhoeverStepsAway)
{
    for (const int lane : {near_lane, middle_lane, far_lane})
    {
        Walk walk{street_with_mice(lane)};
        walk.walk_to(20.0);
        const bool caught = lane == middle_lane;
        EXPECT_EQ(walk.count(EventKind::MiceHit), caught ? 1 : 0) << lane;
        EXPECT_EQ(walk.count(EventKind::MicePassed), caught ? 0 : 1) << lane;
    }
    // Stepping away late, a second after the squeak, is still in time.
    Walk walk{street_with_mice(middle_lane)};
    walk.walk_to(8.0);
    walk.hold({GameButton::A}, 0.9);
    walk.tap(GameButton::Up);
    walk.hold({GameButton::A}, 2.0);
    EXPECT_EQ(walk.count(EventKind::MiceHit), 0);
}

TEST(Street, TheSaltoBackwardLetsMiceOnEveryLaneRunUnder)
{
    for (const double late : {-0.06, 0.0, 0.06})
    {
        Walk walk{street_with_mice(std::nullopt)};
        walk.tap(GameButton::A);
        for (int i = 0; i < 2000 && !walk.mice_are_close(late); ++i)
        {
            walk.step({GameButton::A});
        }
        walk.salto_backward();
        walk.hold({GameButton::A}, 2.0);
        EXPECT_EQ(walk.count(EventKind::MiceHit), 0) << late;
        EXPECT_EQ(walk.count(EventKind::MicePassed), 1) << late;
    }
    Walk stepped{street_with_mice(std::nullopt)};
    stepped.walk_to(8.5);
    stepped.tap(GameButton::Up);
    stepped.hold({GameButton::A}, 2.0);
    EXPECT_EQ(stepped.count(EventKind::MiceHit), 1);
}

// Owner (2026-12-29): caught by the mice is a lost attempt, as in the circus.
TEST(Street, CaughtByMiceTheLevelStartsOverMinusAnAttempt)
{
    using StreetGame = ce::core::LevelGame<ce::core::street::Rules>;
    Campaign campaign;
    campaign.levels = {"mice"};
    StreetGame game{campaign, [](const std::filesystem::path&)
                    {
                        LevelData level = street_with_mice(std::nullopt);
                        level.objects.emplace(level.objects.begin(), std::in_place_type<Food>,
                                              Food{6.0, middle_lane});
                        return level;
                    }};
    InputTracker tracker;
    for (int lost = 1; lost <= game.attempt_count(); ++lost)
    {
        SCOPED_TRACE(lost);
        EXPECT_EQ(game.attempt(), lost);
        for (int i = 0; i < 5000 && game.phase() == GamePhase::Playing; ++i)
        {
            ButtonsDown down{};
            down[static_cast<std::size_t>(GameButton::A)] = i > 5;
            game.step(tracker.next(down), dt);
        }
        ASSERT_EQ(game.phase(), GamePhase::LevelFailed);
        EXPECT_EQ(game.world().elephant().state, ElephantState::Fallen);
        EXPECT_EQ(game.level_score(), 5);
        for (int i = 0; i < 1000 && game.phase() == GamePhase::LevelFailed; ++i)
        {
            game.step(tracker.next(ButtonsDown{}), dt);
        }
    }
    EXPECT_EQ(game.phase(), GamePhase::GameOver);
    EXPECT_EQ(game.score(), 0);
}

// Owner (2026-12-29): only who is not on their rails has nothing to fear, four legs do not help.
TEST(Street, MiceCatchAnElephantOnFourLegsOnTheirLaneOnly)
{
    for (const std::optional<int> lane : {std::optional<int>{}, std::optional{middle_lane},
                                          std::optional{near_lane}, std::optional{far_lane}})
    {
        const bool caught = !lane || *lane == middle_lane;
        Walk walk{street_with_mice(lane)};
        walk.walk_to(8.1);
        walk.hold({}, 3.0);
        EXPECT_EQ(walk.world.elephant().state,
                  caught ? ElephantState::Fallen : ElephantState::Standing);
        EXPECT_EQ(walk.count(EventKind::MiceRun), 1);
        EXPECT_EQ(walk.count(EventKind::MiceHit), caught ? 1 : 0);
        EXPECT_EQ(walk.world.failed(), caught);
    }
}

TEST(Street, MiceCatchAnElephantGettingUp)
{
    Walk walk{street_with_mice(std::nullopt)};
    walk.walk_to(8.1);
    walk.hold({}, 0.5);
    // Up and down again and again until they are here.
    for (int i = 0; i < 40 && walk.count(EventKind::MiceHit) == 0; ++i)
    {
        walk.hold({GameButton::A}, 0.1);
        walk.hold({}, 0.05);
    }
    EXPECT_EQ(walk.count(EventKind::MiceHit), 1);
}

TEST(Street, MiceCatchTheElephantLandingInAJumpForward)
{
    Walk walk{street_with_mice(std::nullopt)};
    walk.walk_to(8.0);
    // Down again among them: they are as long as the jump is short.
    walk.hold({GameButton::A}, 0.75);
    walk.salto();
    ASSERT_EQ(walk.world.elephant().state, ElephantState::Jumping);
    walk.hold({GameButton::A}, 2.0);
    EXPECT_EQ(walk.count(EventKind::MiceHit), 1);
    EXPECT_EQ(walk.count(EventKind::Landed), 0); // caught in the air
    EXPECT_DOUBLE_EQ(walk.world.elephant().y, 0.0);
    EXPECT_TRUE(walk.world.failed());
}

TEST(Street, LanesOfMiceAreOnlyOnTheStreet)
{
    using ce::core::circus::parse_level;
    const std::string mice = "length = 50\n[mice]\nx = 9\nlane = ";
    const LevelData level = parse_level(parse_kv("[level]\nlocation = street\n" + mice + "near\n"));
    EXPECT_EQ(std::get<Mice>(level.objects.at(0)).lane, near_lane);
    const LevelData all = parse_level(parse_kv("[level]\nlocation = street\n" + mice + "all\n"));
    EXPECT_FALSE(std::get<Mice>(all.objects.at(0)).lane.has_value());
    EXPECT_THROW(parse_level(parse_kv("[level]\nlocation = arena\n" + mice + "near\n")), KvError);
    const std::string fight = "[level]\nlocation = arena\nlength = 50\n[clown]\n"
                              "[stage]\nthrows = 8\nmice = 9\n";
    EXPECT_NO_THROW(parse_level(parse_kv(fight)));
    EXPECT_THROW(parse_level(parse_kv(fight + "lane = near\n")), KvError);
    EXPECT_THROW(parse_level(parse_kv(fight + "lane = elephant\n")), KvError);
    std::string on_the_street = fight;
    on_the_street.replace(on_the_street.find("arena"), 5, "street");
    EXPECT_NO_THROW(parse_level(parse_kv(on_the_street + "lane = all\n")));
    EXPECT_THROW(parse_level(parse_kv(on_the_street + "lane = near\n")), KvError);
    const LevelData aimed = parse_level(parse_kv(on_the_street + "lane = elephant\n"));
    EXPECT_TRUE(aimed.clown->stages.front().mice_on_his_lane);
}

TEST(Street, EveryBiteSpeedsUpAndASaltoBackwardSlowsDown)
{
    LevelData level = street({Food{8.0, middle_lane}, Food{12.0, middle_lane}}, 60.0);
    level.speed_up = 0.5;
    Walk walk{level};
    const double slow = walk.world.speed();
    walk.walk_to(14.0);
    EXPECT_DOUBLE_EQ(walk.world.speed(), slow + 1.0);
    walk.salto_backward();
    walk.hold({GameButton::A}, 1.5);
    EXPECT_DOUBLE_EQ(walk.world.speed(), slow + 0.5);
}

// Every food of every level can be eaten in one walk, with time to step over and to jump, and no
// mice catch the elephant - also by a child who jumps a little too early or too late
// and thinks for a while before stepping over.
TEST(Street, AllTheFoodOfEveryLevelCanBeEaten)
{
    const std::vector<std::size_t> foods = {6, 10, 10, 10};
    // And the fifth, the fight with the clown: its own test below.
    const auto campaign = ce::core::load_campaign(ce::core::street::campaign_path(CE_ASSETS_DIR));
    ASSERT_EQ(campaign.levels.size(), foods.size() + 1);
    for (const double late : {-0.15, 0.0, 0.15})
    {
        for (std::size_t n = 0; n < foods.size(); ++n)
        {
            SCOPED_TRACE(campaign.levels[n].string() + ", late " + std::to_string(late));
            const LevelData level = ce::core::street::Rules::load_level(campaign.levels[n]);
            Walk walk{level};
            walk.mice_late = late * 0.4;
            ASSERT_EQ(walk.world.snacks().size(), foods[n]);
            walk.walk_to(level.start_x + 0.1);
            for (std::size_t i = 0; i < foods[n]; ++i)
            {
                const Food food = walk.world.snacks()[i].food;
                walk.walk_over_mice_to(walk.world.elephant().x + 0.3 * walk.world.speed());
                for (int k = 0; k < 2 && walk.world.elephant().lane != food.lane; ++k)
                {
                    walk.tap(walk.world.elephant().lane < food.lane ? GameButton::Up
                                                                    : GameButton::Down);
                }
                if (food.hangs)
                {
                    walk.jump_for(food.x, late);
                }
                walk.walk_over_mice_to(food.x + 0.1);
                EXPECT_TRUE(walk.world.snacks()[i].eaten) << food.x;
            }
            walk.walk_over_mice_to(level.length + 1.0);
            EXPECT_EQ(walk.count(EventKind::MiceHit), 0);
            EXPECT_EQ(walk.count(EventKind::MicePassed), std::ssize(walk.world.mice()));
            // Owner (2026-12-29): the third level - speed, the fourth - mice too.
            EXPECT_EQ(walk.world.speed() > walk.world.tunables().walk_speed, n >= 2);
            EXPECT_EQ(walk.world.mice().empty(), n != 3);
            EXPECT_TRUE(walk.world.finished());
        }
    }
}

namespace
{

LevelData the_fight()
{
    return ce::core::street::Rules::load_level(std::filesystem::path{CE_ASSETS_DIR} /
                                               "minigames/street/levels/level_05.txt");
}

// Steps aside `thinks` seconds after every throw and every pack of mice, the salto backward over
// the mice on all lanes; until the clown is down.
void fight_the_clown(Walk& walk, double thinks)
{
    long seen = 0;
    double wait = -1.0;
    for (int i = 0; i < 100000 && !walk.world.fight()->down && !walk.world.failed(); ++i)
    {
        if (walk.mice_are_close(walk.mice_late))
        {
            walk.salto_backward();
        }
        const long now = walk.count(EventKind::ClownThrow) + walk.count(EventKind::MiceRun);
        wait = now > seen ? thinks : wait;
        seen = now;
        if (wait >= 0.0 && (wait -= dt) < 0.0)
        {
            walk.tap(walk.world.elephant().lane == near_lane ? GameButton::Up : GameButton::Down);
        }
        walk.step({GameButton::A});
    }
}

} // namespace

// Owner (2026-12-29, CEL-00171): the clown at the end of the street - also for a child who thinks
// before stepping aside and is a little early or late over the mice.
TEST(Street, TheClownIsBeatenWithoutLosingAHeart)
{
    for (const double thinks : {0.0, 0.3, 0.6})
    {
        for (const double late : {-0.06, 0.0, 0.06})
        {
            SCOPED_TRACE(std::to_string(thinks) + ", late " + std::to_string(late));
            Walk walk{the_fight()};
            walk.mice_late = late;
            walk.hold({GameButton::A}, 1.0);
            fight_the_clown(walk, thinks);
            ASSERT_TRUE(walk.world.fight()->down);
            EXPECT_EQ(walk.world.fight()->hearts, 3);
            EXPECT_EQ(walk.count(EventKind::ClownThrow), 3 + 5 + 7);
            EXPECT_EQ(walk.count(EventKind::ClownHit), 3);
            // From any lane onto him.
            walk.hold({GameButton::A}, 4.0);
            walk.tap(GameButton::Up);
            walk.salto();
            walk.hold({GameButton::A}, 2.0);
            EXPECT_TRUE(walk.world.finished());
            EXPECT_DOUBLE_EQ(walk.world.elephant().across, walk.world.fight()->across);
        }
    }
}

// Owner: "he walks on while there is a heart, cries a little, but walks".
TEST(Street, AThrowThatHitsCostsAHeartAndTheElephantWalksOn)
{
    Walk walk{the_fight()};
    walk.hold({GameButton::A}, 1.0);
    walk.walk_to(10.0);
    EXPECT_EQ(walk.count(EventKind::HoopTouched), 1);
    EXPECT_EQ(walk.world.fight()->hearts, 2);
    EXPECT_TRUE(walk.world.crying());
    EXPECT_TRUE(walk.world.knocked().has_value());
    EXPECT_EQ(walk.world.elephant().state, ElephantState::Walking);
    walk.hold({GameButton::A}, walk.world.tunables().cry_time - 0.1);
    EXPECT_GT(walk.world.elephant().x, 12.0);
    walk.walk_to(15.9);
    EXPECT_EQ(walk.world.fight()->hearts, 1);
    EXPECT_FALSE(walk.world.failed());
    walk.hold({GameButton::A}, 5.0);
    EXPECT_EQ(walk.world.fight()->hearts, 0);
    EXPECT_TRUE(walk.world.failed());
    // The last thing flies off too, while the elephant lies.
    EXPECT_GT(walk.world.knocked()->age, 1.0);
}

TEST(Street, AThrowCanBeJumpedOver)
{
    Walk walk{the_fight()};
    walk.hold({GameButton::A}, 1.0);
    walk.jump_for(10.0, 0.0);
    walk.walk_to(12.0);
    EXPECT_EQ(walk.count(EventKind::HoopPassed), 1);
    EXPECT_EQ(walk.world.fight()->hearts, 3);
}

TEST(Street, MiceThatCatchTheElephantMissTheClown)
{
    LevelData level = the_fight();
    level.clown->stages.front().throws.clear();
    level.clown->stages.front().mice.x = 5.0;
    Walk walk{level};
    walk.hold({GameButton::A}, 1.0);
    for (int i = 0; i < 2000 && walk.count(EventKind::MiceHit) == 0; ++i)
    {
        walk.step({GameButton::A});
    }
    EXPECT_EQ(walk.world.fight()->hearts, 2);
    EXPECT_EQ(walk.world.fight()->legs, 0);
    EXPECT_EQ(walk.world.fight()->stage, 0U);
    EXPECT_EQ(walk.world.elephant().state, ElephantState::Walking);
    // The next pack comes, and this time it is let past.
    while (walk.count(EventKind::MiceRun) < 2)
    {
        walk.step({GameButton::A});
    }
    EXPECT_EQ(walk.world.mice().back().mice.lane, middle_lane);
    walk.tap(GameButton::Down);
    walk.hold({GameButton::A}, 3.0);
    EXPECT_EQ(walk.world.fight()->legs, 1);
    EXPECT_EQ(walk.world.fight()->hearts, 2);
}

TEST(Street, AStageOnceMoreIsNoFasterThanTheFirstTime)
{
    Walk walk{the_fight()};
    walk.hold({GameButton::A}, 1.0);
    const double slow = walk.world.speed();
    // Steps aside of every throw, but not of the mice.
    for (int i = 0; i < 5000 && walk.count(EventKind::MiceHit) == 0; ++i)
    {
        const long before = walk.count(EventKind::ClownThrow);
        walk.step({GameButton::A});
        if (walk.count(EventKind::ClownThrow) > before)
        {
            walk.tap(walk.world.elephant().lane == near_lane ? GameButton::Up : GameButton::Down);
        }
    }
    EXPECT_EQ(walk.count(EventKind::HoopPassed), 3);
    EXPECT_EQ(walk.world.fight()->hearts, 2);
    EXPECT_DOUBLE_EQ(walk.world.speed(), slow);
}

// Owner (2026-12-29): the elephant cannot just wait on four legs for the mice to win the fight. Off
// their lane it is safe, and the clown, wider than a lane, is not.
TEST(Street, OnFourLegsInTheFightOnlyAnotherLaneSavesFromTheMice)
{
    LevelData level = the_fight();
    level.clown->stages.front().throws.clear();
    level.clown->stages.front().mice.x = 5.0;
    Walk walk{level};
    walk.hold({GameButton::A}, 1.0);
    walk.walk_to(level.start_x + 5.1);
    ASSERT_EQ(walk.count(EventKind::MiceRun), 1);
    Walk aside = walk;
    walk.hold({}, 5.0);
    EXPECT_EQ(walk.world.fight()->hearts, 2);
    EXPECT_EQ(walk.world.fight()->legs, 0);
    EXPECT_EQ(walk.world.fight()->stage, 0U);

    aside.tap(GameButton::Down);
    aside.hold({}, 5.0);
    EXPECT_EQ(aside.world.elephant().state, ElephantState::Standing);
    EXPECT_EQ(aside.world.fight()->hearts, 3);
    EXPECT_EQ(aside.world.fight()->legs, 1);
}

TEST(Street, WaitingForMiceOnEveryLaneInTheFightCostsTheLastHeartToo)
{
    LevelData level = the_fight();
    level.clown->hearts = 1;
    level.clown->stages.erase(level.clown->stages.begin(), level.clown->stages.begin() + 2);
    level.clown->stages.front().throws.clear();
    level.clown->stages.front().mice.x = 5.0;
    ASSERT_FALSE(level.clown->stages.front().mice_on_his_lane);
    Walk walk{level};
    walk.walk_to(level.start_x + 5.1);
    walk.tap(GameButton::Down);
    walk.hold({}, 5.0);
    EXPECT_EQ(walk.count(EventKind::MiceHit), 1);
    EXPECT_TRUE(walk.world.failed());
    EXPECT_EQ(walk.world.fight()->legs, 0);
}

// Owner (2026-12-29): points for jumping over things on the street too, as in the circus.
TEST(Street, AThingJumpedOverBringsPointsAndAThingWalkedPastDoesNot)
{
    LevelData level = the_fight();
    level.clown->stages.front().throws = {8.0};
    level.clown->stages.front().mice.x = 100.0;
    const double x = level.start_x + 8.0;
    const Tunables tunables;
    // The two buttons take two steps: this much earlier is right on time.
    constexpr double exact = -2.0 * dt;
    for (const double late : {-0.1, exact, 0.1})
    {
        SCOPED_TRACE(late);
        Walk over{level};
        over.walk_to(level.start_x + 0.1);
        over.jump_for(x, late);
        over.hold({GameButton::A}, 1.5);
        EXPECT_EQ(over.world.fight()->hearts, 3);
        EXPECT_EQ(over.count(EventKind::SaltoDone), 1);
        EXPECT_GT(over.points, tunables.salto_score(1));
        EXPECT_LE(over.points, tunables.salto_score(1) + 3);
        EXPECT_EQ(over.points == tunables.salto_score(1) + 3, late == exact);
        // As many shout on the street as there are points for exactness, as in the circus.
        EXPECT_EQ(over.world.cheer().spectators, over.points - tunables.salto_score(1));
    }

    // Over it and then aside, still in the air: jumped over all the same. Aside before it: not.
    for (const double aside : {0.05, 0.3})
    {
        SCOPED_TRACE(aside);
        Walk turned{level};
        turned.walk_to(level.start_x + 0.1);
        turned.jump_for(x, 0.0);
        turned.hold({GameButton::A}, aside * tunables.air_time());
        turned.tap(GameButton::Up);
        turned.hold({GameButton::A}, 1.5);
        EXPECT_EQ(turned.count(EventKind::HoopPassed), 1);
        EXPECT_EQ(turned.points > 0, aside > 0.1);
    }

    Walk past{level};
    past.walk_to(level.start_x + 4.0);
    past.tap(GameButton::Up);
    past.walk_to(x + 2.0);
    EXPECT_EQ(past.count(EventKind::HoopPassed), 1);
    EXPECT_EQ(past.points, 0);
    EXPECT_EQ(past.world.cheer().spectators, 0);

    // Down beside it before it is behind: jumped over too. Down onto it: a heart and no points.
    for (const bool aside : {true, false})
    {
        SCOPED_TRACE(aside);
        Walk early{level};
        early.walk_to(level.start_x + 0.1);
        early.jump_for(x - 0.72, 0.0);
        early.hold({GameButton::A}, 0.6 * tunables.air_time());
        if (aside)
        {
            early.tap(GameButton::Up);
        }
        early.hold({GameButton::A}, 1.5);
        EXPECT_EQ(early.world.fight()->hearts, aside ? 3 : 2);
        EXPECT_EQ(early.points > 0, aside);
    }

    // A jump on another lane is not a jump over it.
    Walk beside{level};
    beside.walk_to(level.start_x + 4.0);
    beside.tap(GameButton::Up);
    beside.jump_for(x, 0.0);
    beside.hold({GameButton::A}, 1.5);
    EXPECT_EQ(beside.count(EventKind::HoopPassed), 1);
    EXPECT_EQ(beside.count(EventKind::Landed), 1);
    EXPECT_EQ(beside.points, 0);
}

TEST(Street, MiceJumpedOverBringPointsAndMiceOfAnotherLaneDoNot)
{
    const auto points_over = [](std::optional<int> lane, double aside = -1.0)
    {
        Walk walk{street_with_mice(lane)};
        walk.walk_to(8.1);
        // The salto at the moment the pack of any lane is right under it.
        while (walk.count(EventKind::Jumped) == 0)
        {
            const MicePack& pack = walk.world.mice().front();
            const double way = pack.speed * walk.world.tunables().air_time() / 2.0;
            if (pack.front - Mice::length / 2.0 >= walk.world.elephant().x - way)
            {
                walk.salto_backward();
            }
            walk.step({GameButton::A});
        }
        if (aside >= 0.0)
        {
            walk.hold({GameButton::A}, aside * walk.world.tunables().air_time());
            walk.tap(GameButton::Up);
        }
        walk.hold({GameButton::A}, 2.0);
        EXPECT_EQ(walk.count(EventKind::MicePassed), 1);
        // The street shouts for mice jumped over and only for them.
        EXPECT_EQ(walk.world.cheer().spectators, walk.points > 0 ? 3 : 0);
        return walk.points;
    };
    EXPECT_EQ(points_over(std::nullopt), Tunables{}.salto_score(1));
    EXPECT_EQ(points_over(middle_lane), Tunables{}.salto_score(1));
    EXPECT_EQ(points_over(far_lane), 0);
    // Aside in the air once they are under it.
    EXPECT_EQ(points_over(middle_lane, 0.45), Tunables{}.salto_score(1));
    // From their side onto their lane when they are almost past.
    EXPECT_EQ(points_over(far_lane, 0.45), 0);

    Walk nothing{street({}, 60.0)};
    nothing.walk_to(5.0);
    nothing.salto();
    nothing.hold({GameButton::A}, 2.0);
    EXPECT_EQ(nothing.count(EventKind::Landed), 1);
    EXPECT_EQ(nothing.points, 0);
}

TEST(Street, TheClownKeepsToTheLaneOfTheElephant)
{
    Walk walk{the_fight()};
    walk.hold({GameButton::A}, 1.0);
    walk.tap(GameButton::Down);
    walk.hold({GameButton::A}, 1.0);
    EXPECT_DOUBLE_EQ(walk.world.fight()->across, -0.5);
    walk.tap(GameButton::Up);
    walk.hold({GameButton::A}, 0.5);
    EXPECT_DOUBLE_EQ(walk.world.fight()->across, -0.5); // the middle is his too
}

TEST(Street, WithoutHeartsTheFightStartsOverMinusAnAttempt)
{
    using StreetGame = ce::core::LevelGame<ce::core::street::Rules>;
    Campaign campaign;
    campaign.levels = {"fight"};
    StreetGame game{campaign, [](const std::filesystem::path&)
                    {
                        return the_fight();
                    }};
    InputTracker tracker;
    for (int lost = 1; lost < game.attempt_count(); ++lost)
    {
        SCOPED_TRACE(lost);
        for (int i = 0; i < 5000 && game.phase() == GamePhase::Playing; ++i)
        {
            ButtonsDown down{};
            down[static_cast<std::size_t>(GameButton::A)] = i > 5;
            game.step(tracker.next(down), dt);
        }
        ASSERT_EQ(game.phase(), GamePhase::LevelFailed);
        for (int i = 0; i < 1000 && game.phase() == GamePhase::LevelFailed; ++i)
        {
            game.step(tracker.next(ButtonsDown{}), dt);
        }
        ASSERT_EQ(game.phase(), GamePhase::Playing);
        EXPECT_EQ(game.attempt(), lost + 1);
        EXPECT_EQ(game.world().fight()->hearts, 3);
    }
}

TEST(Street, NumbersOfTheElephantAndOfTheStreet)
{
    const auto config = parse_kv("[circus.elephant]\nwalk_speed = 5\n[street.game]\n"
                                 "food_points = 7\n");
    const Tunables tunables = ce::core::street::Rules::read_tunables(config);
    EXPECT_DOUBLE_EQ(tunables.walk_speed, 5.0);
    EXPECT_DOUBLE_EQ(tunables.food_points, 7.0);
    const auto check = ce::core::street::info.check_config;
    EXPECT_NO_THROW(check(config));
    EXPECT_THROW(check(parse_kv("[street.game]\nfood = 1\n")), KvError);
    EXPECT_THROW(check(parse_kv("[street.gamme]\nfood_points = 1\n")), KvError);
}

TEST(Street, OnlyLevelsOnTheStreet)
{
    const std::filesystem::path arena =
        std::filesystem::path{CE_ASSETS_DIR} / "minigames/circus/levels/level_01.txt";
    EXPECT_THROW(ce::core::street::Rules::load_level(arena), KvError);
}
