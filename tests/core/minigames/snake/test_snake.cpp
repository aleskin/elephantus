#include "core/minigames/snake/game/game.hpp"
#include "core/minigames/snake/settings/config.hpp"
#include "core/minigames/snake/snake.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using ce::core::ButtonsDown;
using ce::core::GameButton;
using ce::core::InputFrame;
using ce::core::InputTracker;
using ce::core::KvDocument;
using ce::core::KvError;
using ce::core::MinigameOutcome;
using ce::core::MinigameSetup;
using ce::core::parse_kv;
using ce::core::snake::Campaign;
using ce::core::snake::Event;
using ce::core::snake::EventKind;
using ce::core::snake::Game;
using ce::core::snake::GamePhase;
using ce::core::snake::LevelData;
using ce::core::snake::Look;
using ce::core::snake::Obstacle;
using ce::core::snake::Pair;
using ce::core::snake::PairState;
using ce::core::snake::parse_level;
using ce::core::snake::Place;
using ce::core::snake::Podium;
using ce::core::snake::Pose;
using ce::core::snake::SnakeMinigame;
using ce::core::snake::Tunables;
using ce::core::snake::Who;
using ce::core::snake::World;

namespace fs = std::filesystem;

namespace
{

constexpr double dt = 1.0 / 120.0;

ButtonsDown buttons(bool a, bool up = false, bool down = false)
{
    ButtonsDown pressed{};
    pressed[static_cast<std::size_t>(GameButton::A)] = a;
    pressed[static_cast<std::size_t>(GameButton::Up)] = up;
    pressed[static_cast<std::size_t>(GameButton::Down)] = down;
    return pressed;
}

// Steps the world with A held until it is no longer Playing-and-walking or `seconds` pass.
struct Driver
{
    World world;
    InputTracker tracker;
    std::vector<Event> events;

    explicit Driver(LevelData level, Tunables tunables = {})
        : world(std::move(level), tunables)
    {
    }

    void step(const ButtonsDown& down)
    {
        const std::vector<Event> now = world.step(tracker.next(down), dt);
        events.insert(events.end(), now.begin(), now.end());
    }

    void hold_a(double seconds)
    {
        for (double t = 0.0; t < seconds && !world.failed() && !world.finished(); t += dt)
        {
            step(buttons(true));
        }
    }

    void join()
    {
        step(buttons(false));
        hold_a(world.tunables().join_time + 2 * dt);
    }

    // Two quick presses: `first`, then `second` a few steps later; A held all along.
    void combo(std::optional<GameButton> first, std::optional<GameButton> second)
    {
        for (const std::optional<GameButton>& button : {first, second})
        {
            if (!button)
            {
                continue;
            }
            step(buttons(true, button == GameButton::Up, button == GameButton::Down));
            step(buttons(true));
            step(buttons(true));
        }
    }

    int count(EventKind kind) const
    {
        int n = 0;
        for (const Event& event : events)
        {
            n += event.kind == kind ? 1 : 0;
        }
        return n;
    }
};

LevelData empty_level(double length = 30.0)
{
    LevelData level;
    level.title = "test";
    level.length = length;
    level.start_x = 1.0;
    return level;
}

LevelData one_obstacle(Place place, double x = 10.0)
{
    LevelData level = empty_level();
    level.obstacles.push_back({place, x});
    return level;
}

struct Move
{
    std::optional<GameButton> first;
    std::optional<GameButton> second;
    const char* name;
};

const std::vector<Move> all_moves = {
    {std::nullopt, std::nullopt, "nothing"},
    {GameButton::Up, std::nullopt, "up"},
    {GameButton::Down, std::nullopt, "down"},
    {GameButton::Up, GameButton::Up, "up, up"},
    {GameButton::Up, GameButton::Down, "up, down"},
    {GameButton::Down, GameButton::Down, "down, down"},
    {GameButton::Down, GameButton::Up, "down, up"},
};

// Does any moment to start `move` get the pair past the obstacle?
bool can_pass(Place place, const Move& move)
{
    for (double lead = 0.0; lead < 6.0; lead += 0.05)
    {
        Driver driver{one_obstacle(place)};
        driver.join();
        while (driver.world.pair().x < 10.0 - lead && !driver.world.failed())
        {
            driver.step(buttons(true));
        }
        driver.combo(move.first, move.second);
        driver.hold_a(3.0);
        if (!driver.world.failed() && driver.count(EventKind::ObstaclePassed) == 1)
        {
            return true;
        }
    }
    return false;
}

} // namespace

TEST(SnakeLevel, ReadsObstaclesAndPodium)
{
    const LevelData level = parse_level(parse_kv("[level]\nlength = 40\nstart = 2\nspeed_up = 0.5\n"
                                                 "[obstacle]\nplace = top\nx = 20\n"
                                                 "[obstacle]\nplace = low\nx = 10\n"
                                                 "[obstacle]\nplace = middle\nx = 15\n"
                                                 "[podium]\nx = 35\n"));
    EXPECT_DOUBLE_EQ(level.length, 40.0);
    EXPECT_DOUBLE_EQ(level.start_x, 2.0);
    EXPECT_DOUBLE_EQ(level.speed_up, 0.5);
    ASSERT_EQ(level.obstacles.size(), 3U);
    EXPECT_EQ(level.obstacles[0].place, Place::Low);
    EXPECT_EQ(level.obstacles[1].place, Place::Middle);
    EXPECT_EQ(level.obstacles[2].place, Place::Top);
    ASSERT_TRUE(level.podium.has_value());
    EXPECT_DOUBLE_EQ(level.podium->height, Podium::default_height);
}

TEST(SnakeLevel, MistakesAreErrors)
{
    EXPECT_THROW(parse_level(parse_kv("[level]\nlength = 40\n[obstacle]\nplace = side\nx = 5\n")),
                 KvError);
    EXPECT_THROW(parse_level(parse_kv("[level]\nlength = 40\n[obstacle]\nplace = low\nx = 50\n")),
                 KvError);
    EXPECT_THROW(parse_level(parse_kv("[level]\nlength = 40\n[hoop]\nx = 5\n")), KvError);
    EXPECT_THROW(parse_level(parse_kv("[level]\nlength = 40\n[podium]\nx = 5\n[podium]\nx = 9\n")),
                 KvError);
}

TEST(SnakeLevel, FeatherFloatsHighOncePerLevel)
{
    const LevelData level = parse_level(parse_kv("[level]\nlength = 40\n"
                                                 "[obstacle]\nplace = top\nx = 20\nlook = feather\n"
                                                 "[obstacle]\nplace = top\nx = 30\n"));
    EXPECT_EQ(level.obstacles[0].look, Look::Feather);
    EXPECT_EQ(level.obstacles[1].look, Look::Plain);
    EXPECT_TRUE(level.obstacles[0].blocks({0.7, 1.0}));
    EXPECT_FALSE(level.obstacles[0].blocks({0.0, 0.5}));
    EXPECT_THROW(parse_level(parse_kv("[level]\nlength = 40\n"
                                      "[obstacle]\nplace = low\nx = 20\nlook = feather\n")),
                 KvError);
    EXPECT_THROW(parse_level(parse_kv("[level]\nlength = 40\n"
                                      "[obstacle]\nplace = top\nx = 20\nlook = lion\n")),
                 KvError);
    EXPECT_THROW(parse_level(parse_kv("[level]\nlength = 40\n"
                                      "[obstacle]\nplace = top\nx = 20\nlook = feather\n"
                                      "[obstacle]\nplace = top\nx = 30\nlook = feather\n")),
                 KvError);
}

TEST(SnakeLevel, RingIsLowAndThePairFliesThroughIt)
{
    const LevelData level = parse_level(parse_kv("[level]\nlength = 40\n"
                                                 "[obstacle]\nplace = low\nx = 20\nlook = ring\n"));
    EXPECT_EQ(level.obstacles[0].look, Look::Ring);
    EXPECT_TRUE(level.obstacles[0].blocks({0.0, 0.5}));
    EXPECT_FALSE(level.obstacles[0].blocks({0.8, 2.3}));
    EXPECT_THROW(parse_level(parse_kv("[level]\nlength = 40\n"
                                      "[obstacle]\nplace = top\nx = 20\nlook = ring\n")),
                 KvError);
    // Inside the ring: from where a low obstacle ends to above the highest flight.
    EXPECT_DOUBLE_EQ(Obstacle::ring_centre - Obstacle::ring_radius, Obstacle::low_height);
    Pair flying;
    flying.pose = Pose::FlyTogether;
    flying.y = Tunables{}.fly_height;
    EXPECT_LT(parrot_span(flying).top, Obstacle::ring_centre + Obstacle::ring_radius);
}

TEST(SnakeLevel, TheLevelFilesLoad)
{
    const Campaign campaign =
        ce::core::snake::load_campaign(ce::core::snake::campaign_path(CE_ASSETS_DIR));
    ASSERT_EQ(campaign.levels.size(), 3U);
    EXPECT_EQ(ce::core::snake::load_level(campaign.levels[0]).obstacles.size(), 3U);
    EXPECT_EQ(ce::core::snake::load_level(campaign.levels[1]).obstacles.size(), 10U);
    const LevelData third = ce::core::snake::load_level(campaign.levels[2]);
    EXPECT_EQ(third.obstacles.size(), 10U);
    EXPECT_GT(third.speed_up, 0.0);
    for (const auto& path : campaign.levels)
    {
        SCOPED_TRACE(path.string());
        int feathers = 0;
        int rings = 0;
        for (const Obstacle& obstacle : ce::core::snake::load_level(path).obstacles)
        {
            feathers += obstacle.look == Look::Feather ? 1 : 0;
            rings += obstacle.look == Look::Ring ? 1 : 0;
        }
        EXPECT_EQ(feathers, 1);
        // Owner (2026-12-17): rings, but not on the training level.
        EXPECT_EQ(rings > 0, path != campaign.levels.front());
    }
}

TEST(SnakeWorld, AJoinsThePairAndLettingGoSplitsItAgain)
{
    Driver driver{empty_level()};
    EXPECT_EQ(driver.world.pair().state, PairState::Apart);
    driver.step(buttons(true));
    EXPECT_EQ(driver.world.pair().state, PairState::Joining);
    driver.step(buttons(false));
    EXPECT_EQ(driver.world.pair().state, PairState::Apart);

    driver.join();
    EXPECT_EQ(driver.world.pair().state, PairState::Together);
    EXPECT_EQ(driver.count(EventKind::Joined), 1);
}

TEST(SnakeWorld, AHeldAtTheStartDoesNotJoin)
{
    Driver driver{empty_level()};
    driver.tracker.next(buttons(true));
    driver.step(buttons(true));
    EXPECT_EQ(driver.world.pair().state, PairState::Apart);
}

TEST(SnakeWorld, CrawlsWhileAIsHeld)
{
    Driver driver{empty_level()};
    driver.join();
    const double x = driver.world.pair().x;
    driver.hold_a(1.0);
    EXPECT_NEAR(driver.world.pair().x - x, driver.world.tunables().crawl_speed, 0.05);
    EXPECT_FALSE(driver.world.failed());
}

TEST(SnakeWorld, LettingGoOfAThrowsTheParrotOff)
{
    Driver driver{empty_level()};
    driver.join();
    driver.hold_a(0.5);
    const double grace = driver.world.tunables().fall_grace;
    for (double t = 0.0; t < grace - 2 * dt; t += dt)
    {
        driver.step(buttons(false));
    }
    EXPECT_FALSE(driver.world.failed());
    driver.hold_a(0.2);
    for (double t = 0.0; t < grace + 2 * dt; t += dt)
    {
        driver.step(buttons(false));
    }
    ASSERT_TRUE(driver.world.failed());
    EXPECT_TRUE(driver.world.pair().fell_off);
    EXPECT_EQ(driver.world.pair().hit, Who::Parrot);
    EXPECT_EQ(driver.count(EventKind::Hit), 1);
}

TEST(SnakeWorld, AMoveDoesNotNeedA)
{
    Driver driver{empty_level()};
    driver.join();
    driver.step(buttons(true, true));
    driver.step(buttons(false));
    driver.step(buttons(false, true));
    ASSERT_EQ(driver.world.pair().pose, Pose::FlyTogether);
    const double x = driver.world.pair().x;
    while (driver.world.pair().pose == Pose::FlyTogether && !driver.world.failed())
    {
        driver.step(buttons(false));
    }
    EXPECT_FALSE(driver.world.failed());
    EXPECT_GT(driver.world.pair().x, x);
}

TEST(SnakeWorld, FirstPressChangesThePoseAndTheWindowRunsOut)
{
    Driver driver{empty_level()};
    driver.join();
    driver.step(buttons(true, true));
    EXPECT_EQ(driver.world.pair().pose, Pose::WingsOpen);
    driver.hold_a(driver.world.tunables().combo_window + 2 * dt);
    EXPECT_EQ(driver.world.pair().pose, Pose::Normal);
    driver.step(buttons(true, false, true));
    EXPECT_EQ(driver.world.pair().pose, Pose::Pressed);
}

TEST(SnakeWorld, SecondPressMakesTheMove)
{
    const std::map<std::string, Pose> expected = {{"up, up", Pose::FlyTogether},
                                                  {"up, down", Pose::ParrotUp},
                                                  {"down, down", Pose::Ducked},
                                                  {"down, up", Pose::ParrotUp}};
    for (const Move& move : all_moves)
    {
        if (!move.second)
        {
            continue;
        }
        Driver driver{empty_level()};
        driver.join();
        driver.combo(move.first, move.second);
        EXPECT_EQ(driver.world.pair().pose, expected.at(move.name)) << move.name;
    }
}

TEST(SnakeWorld, UpUpLiftsTheSnake)
{
    Driver driver{empty_level()};
    driver.join();
    driver.combo(GameButton::Up, GameButton::Up);
    double highest = 0.0;
    for (int i = 0; i < 200; ++i)
    {
        driver.step(buttons(true));
        highest = std::max(highest, driver.world.pair().y);
    }
    EXPECT_NEAR(highest, driver.world.tunables().fly_height, 0.05);
    EXPECT_DOUBLE_EQ(driver.world.pair().y, 0.0);
    EXPECT_EQ(driver.count(EventKind::Landed), 1);
}

TEST(SnakeWorld, EveryObstacleIsPassedOnlyByItsMoves)
{
    // Owner (2026-12-16): at the bar, up, down and down, up are the same move.
    const std::map<Place, std::set<std::string>> right = {{Place::Low, {"up, up"}},
                                                          {Place::Middle, {"up, down", "down, up"}},
                                                          {Place::Top, {"down, down"}}};
    for (const auto& [place, names] : right)
    {
        for (const Move& move : all_moves)
        {
            EXPECT_EQ(can_pass(place, move), names.contains(move.name))
                << "place " << static_cast<int>(place) << ", move " << move.name;
        }
    }
}

TEST(SnakeWorld, TheOneWhoHitsIsKnown)
{
    {
        // Up only at the bar: they run into it together (owner, 2026-12-02).
        Driver driver{one_obstacle(Place::Middle, 6.0)};
        driver.join();
        while (driver.world.pair().x < 5.0)
        {
            driver.step(buttons(true));
        }
        driver.step(buttons(true, true));
        driver.hold_a(1.0);
        ASSERT_TRUE(driver.world.failed());
        EXPECT_EQ(driver.world.pair().hit, Who::Both);
    }
    {
        // Down only under a high obstacle: the snake is low, the parrot hits it.
        Driver driver{one_obstacle(Place::Top, 6.0)};
        driver.join();
        while (driver.world.pair().x < 5.0)
        {
            driver.step(buttons(true));
        }
        driver.step(buttons(true, false, true));
        driver.hold_a(1.0);
        ASSERT_TRUE(driver.world.failed());
        EXPECT_EQ(driver.world.pair().hit, Who::Parrot);
    }
    {
        // Nothing at a low obstacle: both run into it.
        Driver driver{one_obstacle(Place::Low, 6.0)};
        driver.join();
        driver.hold_a(3.0);
        ASSERT_TRUE(driver.world.failed());
        EXPECT_EQ(driver.world.pair().hit, Who::Both);
        EXPECT_EQ(driver.count(EventKind::Hit), 1);
    }
}

TEST(SnakeWorld, PassedObstaclesSpeedThePairUp)
{
    LevelData level = one_obstacle(Place::Top, 6.0);
    level.speed_up = 0.5;
    Driver driver{level};
    driver.join();
    while (driver.world.pair().x < 6.0 - 1.2)
    {
        driver.step(buttons(true));
    }
    driver.combo(GameButton::Down, GameButton::Down);
    driver.hold_a(2.0);
    ASSERT_FALSE(driver.world.failed());
    EXPECT_EQ(driver.world.speed_ups(), 1);
    EXPECT_DOUBLE_EQ(driver.world.speed(), driver.world.tunables().crawl_speed + 0.5);
}

TEST(SnakeWorld, NoSpeedUpsOnALevelWithoutASpeedUp)
{
    Driver driver{one_obstacle(Place::Top, 6.0)};
    driver.join();
    while (driver.world.pair().x < 6.0 - 1.2)
    {
        driver.step(buttons(true));
    }
    driver.combo(GameButton::Down, GameButton::Down);
    driver.hold_a(2.0);
    ASSERT_EQ(driver.count(EventKind::ObstaclePassed), 1);
    EXPECT_EQ(driver.world.speed_ups(), 0);
}

TEST(SnakeWorld, PointsForMovesTwiceOverAnObstacle)
{
    const Tunables tunables;
    EXPECT_EQ(tunables.move_score(0), 5);
    EXPECT_EQ(tunables.move_score(1), 10);
    EXPECT_EQ(tunables.move_score(1, 2), 14);

    Driver driver{one_obstacle(Place::Top, 6.0)};
    driver.join();
    while (driver.world.pair().x < 6.0 - 1.2)
    {
        driver.step(buttons(true));
    }
    driver.combo(GameButton::Down, GameButton::Down);
    driver.hold_a(2.0);
    int moves = 0;
    for (const Event& event : driver.events)
    {
        if (event.kind == EventKind::MoveDone)
        {
            ++moves;
            EXPECT_EQ(event.pose, Pose::Ducked);
            EXPECT_EQ(event.obstacles, 1);
        }
    }
    EXPECT_EQ(moves, 1);
}

TEST(SnakeWorld, LandingOnThePodiumFinishesTheLevel)
{
    LevelData level = empty_level();
    level.podium = Podium{12.0};
    Driver driver{level};
    driver.join();
    const double lead = driver.world.tunables().crawl_speed * 0.85;
    while (driver.world.pair().x < 12.0 - lead)
    {
        driver.step(buttons(true));
    }
    driver.combo(GameButton::Up, GameButton::Up);
    driver.hold_a(2.0);
    ASSERT_TRUE(driver.world.finished());
    EXPECT_EQ(driver.world.pair().state, PairState::Greeting);
    EXPECT_DOUBLE_EQ(driver.world.pair().y, Podium::default_height);
    EXPECT_EQ(driver.count(EventKind::LevelFinished), 1);
}

TEST(SnakeWorld, CrawlingIntoThePodiumIsAHit)
{
    LevelData level = empty_level();
    level.podium = Podium{12.0};
    Driver driver{level};
    driver.join();
    driver.hold_a(5.0);
    EXPECT_TRUE(driver.world.failed());
}

TEST(SnakeWorld, WithoutAPodiumTheEndOfThePathFinishes)
{
    Driver driver{empty_level(5.0)};
    driver.join();
    driver.hold_a(3.0);
    EXPECT_TRUE(driver.world.finished());
}

TEST(SnakeGame, AHitTakesAnAttemptAndStartsTheLevelOver)
{
    Campaign campaign;
    campaign.levels.push_back("one");
    Game game{campaign, [](const fs::path&)
              {
                  return one_obstacle(Place::Low, 4.0);
              }};
    InputTracker tracker;
    game.step(tracker.next(buttons(false)), dt);
    for (int i = 0; i < 600 && game.phase() == GamePhase::Playing; ++i)
    {
        game.step(tracker.next(buttons(true)), dt);
    }
    ASSERT_EQ(game.phase(), GamePhase::LevelFailed);
    for (int i = 0; i < 200 && game.phase() == GamePhase::LevelFailed; ++i)
    {
        game.step(tracker.next(buttons(false)), dt);
    }
    EXPECT_EQ(game.phase(), GamePhase::Playing);
    EXPECT_EQ(game.attempt(), 2);
    EXPECT_EQ(game.world().pair().state, PairState::Apart);
}

TEST(SnakeMinigameModule, InfoAndConfig)
{
    EXPECT_EQ(ce::core::snake::info.id, "snake");
    EXPECT_EQ(ce::core::snake::campaign_path("assets"),
              fs::path{"assets/minigames/snake/levels/campaign.txt"});

    Campaign campaign;
    campaign.levels.push_back("one");
    const auto loader = [](const fs::path&)
    {
        return empty_level(3.0);
    };
    EXPECT_THROW((SnakeMinigame{campaign, loader, KvDocument{}, MinigameSetup{2}}),
                 std::invalid_argument);
    SnakeMinigame game{campaign, loader, parse_kv("[snake.pair]\ncrawl_speed = 4\n")};
    EXPECT_DOUBLE_EQ(game.game().world().tunables().crawl_speed, 4.0);
    EXPECT_DOUBLE_EQ(game.game().world().tunables().call_lead, 0.45);
    EXPECT_DOUBLE_EQ(
        ce::core::snake::read_tunables(parse_kv("[snake.game]\ncall_lead = 0.5\n")).call_lead,
        0.5);
    EXPECT_EQ(game.outcome(), MinigameOutcome::Playing);

    EXPECT_THROW(ce::core::snake::check_config(parse_kv("[snake.pair]\nspeed = 4\n")), KvError);
    EXPECT_THROW(ce::core::snake::check_config(parse_kv("[snake.tail]\nx = 4\n")), KvError);
    EXPECT_THROW(ce::core::snake::check_config(parse_kv("[snake.game]\nattempts = 0\n")), KvError);
    EXPECT_NO_THROW(ce::core::snake::check_config(parse_kv("[circus.elephant]\nwalk_speed = 9\n")));
}

TEST(SnakeLevel, EveryLevelCanBeFinished)
{
    const Campaign campaign =
        ce::core::snake::load_campaign(ce::core::snake::campaign_path(CE_ASSETS_DIR));
    for (const fs::path& path : campaign.levels)
    {
        const LevelData level = ce::core::snake::load_level(path);
        Driver driver{level};
        driver.join();
        std::size_t next = 0;
        bool podium_done = false;
        for (int i = 0; i < 20000 && !driver.world.failed() && !driver.world.finished(); ++i)
        {
            const double speed = driver.world.speed();
            const double x = driver.world.pair().x;
            if (next < level.obstacles.size())
            {
                const Obstacle& obstacle = level.obstacles[next];
                const double lead = obstacle.place == Place::Low ? speed * 0.5 : speed * 0.45;
                if (x >= obstacle.x - lead)
                {
                    driver.combo(obstacle.place == Place::Top ? GameButton::Down : GameButton::Up,
                                 obstacle.place == Place::Low ? GameButton::Up : GameButton::Down);
                    ++next;
                    continue;
                }
            }
            else if (level.podium && !podium_done && x >= level.podium->x - speed * 0.85)
            {
                driver.combo(GameButton::Up, GameButton::Up);
                podium_done = true;
                continue;
            }
            driver.step(buttons(true));
        }
        EXPECT_TRUE(driver.world.finished())
            << path.filename() << " at x " << driver.world.pair().x;
        EXPECT_EQ(driver.count(EventKind::ObstaclePassed), static_cast<int>(level.obstacles.size()))
            << path.filename();
    }
}

namespace
{

// The move for every place: obstacles in order, then the podium.
Move move_for(const LevelData& level, std::size_t place)
{
    if (place >= level.obstacles.size())
    {
        return {GameButton::Up, GameButton::Up, "podium"};
    }
    const Place where = level.obstacles[place].place;
    return {where == Place::Top ? GameButton::Down : GameButton::Up,
            where == Place::Low ? GameButton::Up : GameButton::Down, "obstacle"};
}

// Crawls and starts the next move `call_lead` seconds after every "Alle-op!".
void move_on_the_call(Driver& driver, const LevelData& level)
{
    driver.join();
    const double lead = driver.world.tunables().call_lead;
    std::size_t calls = 0;
    for (int i = 0; i < 20000 && !driver.world.failed() && !driver.world.finished(); ++i)
    {
        driver.step(buttons(true));
        const auto now = static_cast<std::size_t>(driver.count(EventKind::TrickCall));
        if (now > calls)
        {
            calls = now;
            driver.hold_a(lead - dt);
            const Move move = move_for(level, calls - 1);
            driver.combo(move.first, move.second);
        }
    }
}

} // namespace

TEST(SnakeWorld, NoAlleOpBeforeJoiningOrWithoutObstacles)
{
    Driver apart{one_obstacle(Place::Low, 3.0)};
    for (int i = 0; i < 240; ++i)
    {
        apart.step(buttons(false));
    }
    EXPECT_EQ(apart.count(EventKind::TrickCall), 0);

    Driver empty{empty_level(8.0)};
    empty.join();
    empty.hold_a(4.0);
    EXPECT_EQ(empty.count(EventKind::TrickCall), 0);
}

TEST(SnakeWorld, MovingOnTheAlleOpPassesEveryKindOfObstacle)
{
    for (const Place place : {Place::Low, Place::Middle, Place::Top})
    {
        const LevelData level = one_obstacle(place);
        Driver driver{level};
        move_on_the_call(driver, level);
        EXPECT_EQ(driver.count(EventKind::TrickCall), 1) << static_cast<int>(place);
        EXPECT_EQ(driver.count(EventKind::ObstaclePassed), 1) << static_cast<int>(place);
        EXPECT_TRUE(driver.world.finished()) << static_cast<int>(place);
    }
}

TEST(SnakeWorld, FlyingOnTheAlleOpLandsOnThePodium)
{
    LevelData level = empty_level();
    level.podium = Podium{12.0};
    Driver driver{level};
    move_on_the_call(driver, level);
    EXPECT_EQ(driver.count(EventKind::TrickCall), 1);
    EXPECT_TRUE(driver.world.finished());
}

// Owner (2026-12-20, CEL-00129): a move of its own makes the ringmaster cheer; a move over an
// obstacle or onto the podium does not.
TEST(SnakeWorld, FreeMoveIsCheeredButNotOneOverAnObstacleOrOntoThePodium)
{
    for (const Move& move : all_moves)
    {
        if (!move.second)
        {
            continue;
        }
        Driver driver{empty_level()};
        driver.join();
        driver.hold_a(0.5);
        driver.combo(move.first, move.second);
        driver.hold_a(2.0);
        ASSERT_FALSE(driver.world.failed()) << move.name;
        EXPECT_EQ(driver.count(EventKind::MoveDone), 1) << move.name;
        EXPECT_EQ(driver.count(EventKind::FreeTrick), 1) << move.name;
    }
    for (const Place place : {Place::Low, Place::Middle, Place::Top})
    {
        const LevelData level = one_obstacle(place);
        Driver driver{level};
        move_on_the_call(driver, level);
        EXPECT_GE(driver.count(EventKind::MoveDone), 1) << static_cast<int>(place);
        EXPECT_EQ(driver.count(EventKind::FreeTrick), 0) << static_cast<int>(place);
    }
    LevelData level = empty_level();
    level.podium = Podium{12.0};
    Driver driver{level};
    move_on_the_call(driver, level);
    EXPECT_TRUE(driver.world.finished());
    EXPECT_EQ(driver.count(EventKind::FreeTrick), 0);
}

// Owner (2026-12-19, CEL-00128): the voice is a hint, so following it finishes every level,
// one "Alle-op!" for every obstacle and the podium.
TEST(SnakeLevel, MovingOnTheAlleOpFinishesEveryLevel)
{
    const Campaign campaign =
        ce::core::snake::load_campaign(ce::core::snake::campaign_path(CE_ASSETS_DIR));
    for (const fs::path& path : campaign.levels)
    {
        const LevelData level = ce::core::snake::load_level(path);
        Driver driver{level};
        move_on_the_call(driver, level);
        const int places = static_cast<int>(level.obstacles.size()) + (level.podium ? 1 : 0);
        EXPECT_TRUE(driver.world.finished())
            << path.filename() << " at x " << driver.world.pair().x;
        EXPECT_EQ(driver.count(EventKind::TrickCall), places) << path.filename();
        EXPECT_EQ(driver.count(EventKind::ObstaclePassed), static_cast<int>(level.obstacles.size()))
            << path.filename();
    }
}
