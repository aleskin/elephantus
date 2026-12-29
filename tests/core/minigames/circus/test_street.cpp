#include "core/input/input_frame.hpp"
#include "core/minigames/circus/game/game.hpp"
#include "core/minigames/circus/level/level.hpp"
#include "core/minigames/circus/world/world.hpp"
#include "core/text/kv_file.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <initializer_list>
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
using ce::core::circus::middle_lane;
using ce::core::circus::near_lane;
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

// Every food of the level can be eaten in one walk, with time to step over and to jump.
TEST(Street, AllTheFoodOfTheLevelCanBeEaten)
{
    const LevelData level = ce::core::circus::load_level(std::filesystem::path{CE_ASSETS_DIR} /
                                                         "minigames/circus/levels/level_06.txt");
    ASSERT_TRUE(level.street());
    Walk walk{level};
    const double half_jump =
        walk.world.tunables().walk_speed * walk.world.tunables().air_time() / 2.0;
    walk.walk_to(level.start_x + 0.1);
    for (std::size_t i = 0; i < walk.world.snacks().size(); ++i)
    {
        const Food food = walk.world.snacks()[i].food;
        for (int k = 0; k < 2 && walk.world.elephant().lane != food.lane; ++k)
        {
            walk.tap(walk.world.elephant().lane < food.lane ? GameButton::Up : GameButton::Down);
        }
        if (food.hangs)
        {
            walk.walk_to(food.x - half_jump);
            walk.salto();
            walk.hold({GameButton::A}, walk.world.tunables().air_time());
        }
        walk.walk_to(food.x + 0.1);
        EXPECT_TRUE(walk.world.snacks()[i].eaten) << food.x;
    }
    walk.walk_to(level.length + 1.0);
    EXPECT_TRUE(walk.world.finished());
}
