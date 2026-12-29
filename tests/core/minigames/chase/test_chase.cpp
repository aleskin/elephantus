#include "core/minigames/chase/chase.hpp"
#include "core/minigames/chase/settings/config.hpp"
#include "core/minigames/chase/world/world.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <initializer_list>
#include <stdexcept>
#include <vector>

namespace ce::core::chase
{

namespace
{

constexpr double dt = 1.0 / 120.0;

// A ring around one hedge and a long corridor under it.
Maze ring()
{
    return Maze{{
        "###########",
        "#...#.....#",
        "#.#.#####.#",
        "#.........#",
        "###########",
    }};
}

int count(const std::vector<Event>& events, Event event)
{
    return static_cast<int>(std::count(events.begin(), events.end(), event));
}

// Runs the world with the same buttons; everything that happened.
std::vector<Event> run(World& world, std::optional<Direction> snake,
                       std::optional<Direction> parrot, double seconds)
{
    std::vector<Event> all;
    for (double t = 0.0; t < seconds; t += dt)
    {
        const std::vector<Event> events = world.step(snake, parrot, dt);
        all.insert(all.end(), events.begin(), events.end());
    }
    return all;
}

int open_ways(const Maze& maze, Cell cell)
{
    return static_cast<int>(std::count_if(directions.begin(), directions.end(),
                                          [&](Direction direction)
                                          {
                                              return !maze.wall(next_cell(cell, direction));
                                          }));
}

} // namespace

TEST(ChaseMaze, HasNoDeadEndsAndIsAllConnected)
{
    for (std::uint64_t seed = 0; seed < 50; ++seed)
    {
        SCOPED_TRACE(seed);
        Dice dice{seed};
        const Maze maze{19, 11, 0.35, dice};
        const std::vector<int> steps = maze.distances({1, 1});
        for (int y = 0; y < maze.height(); ++y)
        {
            for (int x = 0; x < maze.width(); ++x)
            {
                const Cell cell{x, y};
                const bool edge =
                    x == 0 || y == 0 || x == maze.width() - 1 || y == maze.height() - 1;
                if (edge)
                {
                    EXPECT_TRUE(maze.wall(cell));
                }
                else if (!maze.wall(cell))
                {
                    EXPECT_GE(open_ways(maze, cell), 2) << x << ' ' << y;
                    EXPECT_GE(steps[maze.index(cell)], 0) << x << ' ' << y;
                }
            }
        }
    }
}

TEST(ChaseMaze, WrongSizeIsAnError)
{
    Dice dice{1};
    EXPECT_THROW((Maze{18, 11, 0.3, dice}), std::invalid_argument);
    EXPECT_THROW((Maze{19, 3, 0.3, dice}), std::invalid_argument);
    EXPECT_THROW((Maze{-19, 11, 0.3, dice}), std::invalid_argument);
    EXPECT_THROW((Maze{{"###", "#"}}), std::invalid_argument);
}

TEST(ChaseWorld, TheSameSeedGivesTheSameRound)
{
    World one{Tunables{}, 7};
    World two{Tunables{}, 7};
    EXPECT_EQ(one.head().to, two.head().to);
    EXPECT_EQ(one.parrot().to, two.parrot().to);
    EXPECT_EQ(run(one, Direction::Up, Direction::Left, 20.0),
              run(two, Direction::Up, Direction::Left, 20.0));
    EXPECT_EQ(one.head().to, two.head().to);
}

TEST(ChaseWorld, TheSnakeCrawlsByHerselfTheParrotStands)
{
    World world{Tunables{}, ring(), {1, 3}, Direction::Right, {9, 1}};
    run(world, std::nullopt, std::nullopt, 1.5);
    EXPECT_GT(point_of(world.head()).x, 4.0);
    EXPECT_EQ(world.parrot().to, (Cell{9, 1}));
    EXPECT_EQ(world.body().size(), 3U);
}

TEST(ChaseWorld, TheParrotStopsWhenLetGoAndAtAHedge)
{
    World world{Tunables{}, ring(), {1, 1}, Direction::Down, {7, 3}};
    run(world, std::nullopt, Direction::Right, 0.1);
    EXPECT_EQ(world.parrot().to, (Cell{8, 3}));
    run(world, std::nullopt, std::nullopt, 0.5);
    EXPECT_EQ(world.parrot().to, (Cell{8, 3}));
    EXPECT_EQ(world.parrot().from, (Cell{8, 3}));
    run(world, std::nullopt, Direction::Down, 0.5);
    EXPECT_EQ(world.parrot().to, (Cell{8, 3}));
}

TEST(ChaseWorld, ATurnPressedEarlyWaitsForTheCorner)
{
    World world{Tunables{}, ring(), {1, 2}, Direction::Down, {9, 1}};
    // Right is a hedge here, and open in the corridor below.
    world.step(Direction::Right, std::nullopt, dt);
    EXPECT_EQ(world.heading(), Direction::Down);
    run(world, std::nullopt, std::nullopt, 1.0);
    EXPECT_EQ(world.heading(), Direction::Right);
    EXPECT_EQ(world.head().to.y, 3);
    EXPECT_GT(world.head().to.x, 1);
}

TEST(ChaseWorld, TheSnakeDoesNotTurnBackIntoHerself)
{
    World world{Tunables{}, ring(), {1, 3}, Direction::Right, {9, 1}};
    run(world, std::nullopt, std::nullopt, 1.0);
    run(world, Direction::Left, std::nullopt, 0.5);
    EXPECT_EQ(world.heading(), Direction::Right);
    EXPECT_EQ(world.lives(), 3);
}

TEST(ChaseWorld, AHedgeCostsALifeAfterTheGraceAndThreeEndTheRound)
{
    const Tunables tunables;
    // The end of the upper corridor: only the way back.
    World world{tunables, ring(), {8, 1}, Direction::Left, {1, 1}};
    const std::vector<Event> first = run(world, std::nullopt, std::nullopt, 1.0);
    EXPECT_EQ(count(first, Event::Bumped), 0);
    const std::vector<Event> then = run(world, std::nullopt, std::nullopt, 1.2);
    EXPECT_EQ(count(then, Event::Bumped), 1);
    EXPECT_EQ(world.lives(), 2);
    EXPECT_GT(world.resting(), 0.0);

    std::vector<Event> all;
    while (world.winner() == Winner::Nobody)
    {
        const std::vector<Event> events = world.step(Direction::Up, std::nullopt, dt);
        all.insert(all.end(), events.begin(), events.end());
    }
    EXPECT_EQ(world.winner(), Winner::Parrot);
    EXPECT_EQ(count(all, Event::NoLives), 1);
    EXPECT_EQ(world.lives(), 0);
    EXPECT_TRUE(world.step(Direction::Up, Direction::Up, dt).empty());
}

TEST(ChaseWorld, RunningIntoHerselfCostsALife)
{
    Tunables tunables;
    tunables.start_length = 12.0;
    // Round the ring of eight cells: she comes back to her own tail.
    World world{tunables, ring(), {1, 3}, Direction::Up, {9, 1}};
    std::vector<Event> all;
    for (int i = 0; i < 1200 && world.lives() == 3; ++i)
    {
        const Cell at = world.head().to;
        Direction turn = Direction::Left;
        if (at.x == 1 && at.y > 1)
        {
            turn = Direction::Up;
        }
        else if (at.y == 1 && at.x < 3)
        {
            turn = Direction::Right;
        }
        else if (at.x == 3 && at.y < 3)
        {
            turn = Direction::Down;
        }
        const std::vector<Event> events = world.step(turn, std::nullopt, dt);
        all.insert(all.end(), events.begin(), events.end());
    }
    EXPECT_EQ(count(all, Event::Bumped), 1);
    EXPECT_EQ(world.lives(), 2);
}

TEST(ChaseWorld, AfterABumpSheStartsFarFromTheParrotAndNotOnAFruit)
{
    for (std::uint64_t seed = 0; seed < 30; ++seed)
    {
        SCOPED_TRACE(seed);
        World world{Tunables{}, seed};
        std::optional<Direction> way = Direction::Left;
        for (int i = 0; world.winner() == Winner::Nobody; ++i)
        {
            const int lives = world.lives();
            way = i % 40 == 0 ? directions[static_cast<std::size_t>(i / 40) % 4] : way;
            world.step(std::nullopt, way, dt);
            if (world.lives() == lives || world.lives() == 0)
            {
                continue;
            }
            const Cell start = world.head().to;
            const std::vector<int> steps = world.maze().distances(world.parrot().to);
            const int farthest = *std::max_element(steps.begin(), steps.end());
            EXPECT_GE(steps[world.maze().index(start)] * 4, farthest * 3);
            EXPECT_EQ(std::count(world.fruits().begin(), world.fruits().end(), start), 0);
        }
    }
}

TEST(ChaseWorld, TheParrotTurnsBackHalfway)
{
    World world{Tunables{}, ring(), {1, 1}, Direction::Down, {7, 3}};
    world.step(std::nullopt, Direction::Right, dt);
    run(world, std::nullopt, Direction::Right, 0.1);
    const double x = point_of(world.parrot()).x;
    EXPECT_GT(x, 7.2);
    world.step(std::nullopt, Direction::Left, dt);
    EXPECT_LT(point_of(world.parrot()).x, x);
    EXPECT_GT(point_of(world.parrot()).x, 7.0);
    EXPECT_EQ(world.parrot().to, (Cell{7, 3}));
}

TEST(ChaseWorld, TheParrotDoesNotTurnBackIntoTheSnake)
{
    Tunables tunables;
    tunables.hug_reach = 0.01; // to look at the cells only
    tunables.snake_speed = 30.0;
    World world{tunables, ring(), {4, 3}, Direction::Right, {6, 3}};
    // He sets off to {7, 3}; in the next steps she takes the cell he left.
    world.step(std::nullopt, Direction::Right, dt);
    while (world.head().to != Cell{6, 3})
    {
        world.step(std::nullopt, Direction::Right, dt);
    }
    ASSERT_EQ(world.parrot().from, (Cell{6, 3}));
    world.step(std::nullopt, Direction::Left, dt);
    EXPECT_EQ(world.parrot().to, (Cell{7, 3}));
}

TEST(ChaseWorld, ALyingSnakeDoesNotHug)
{
    Tunables tunables;
    tunables.hug_reach = 6.0; // long arms: from every start far along the way, not from the first
    World world{tunables,
                Maze{{
                    "###############",
                    "#...#.........#",
                    "#.#.#########.#",
                    "#.............#",
                    "###############",
                }},
                {13, 1},
                Direction::Up,
                {5, 1}};
    while (world.resting() <= 0.0)
    {
        world.step(std::nullopt, std::nullopt, dt);
        ASSERT_EQ(world.winner(), Winner::Nobody);
    }
    const Point head = point_of(world.head());
    ASSERT_LT(std::hypot(head.x - 5.0, head.y - 1.0), tunables.hug_reach);
    while (world.resting() > dt)
    {
        world.step(std::nullopt, std::nullopt, dt);
        ASSERT_EQ(world.winner(), Winner::Nobody);
    }
    run(world, std::nullopt, std::nullopt, 0.1);
    EXPECT_EQ(world.winner(), Winner::Snake);
}

TEST(ChaseWorld, FaceToFaceIsAHugToo)
{
    World world{Tunables{}, ring(), {1, 3}, Direction::Right, {8, 3}};
    const std::vector<Event> events = run(world, std::nullopt, Direction::Left, 2.0);
    EXPECT_EQ(count(events, Event::Hugged), 1);
}

TEST(ChaseWorld, TheSnakeHugsTheParrot)
{
    World world{Tunables{}, ring(), {1, 3}, Direction::Right, {7, 3}};
    const std::vector<Event> events = run(world, std::nullopt, std::nullopt, 3.0);
    EXPECT_EQ(count(events, Event::Hugged), 1);
    EXPECT_EQ(world.winner(), Winner::Snake);
}

TEST(ChaseWorld, TheTailShutsTheWayForTheParrot)
{
    Tunables tunables;
    tunables.start_length = 5.0;
    World world{tunables, ring(), {3, 3}, Direction::Right, {1, 3}};
    run(world, std::nullopt, std::nullopt, 0.6);
    run(world, std::nullopt, Direction::Right, 0.4);
    // Behind the tail, which still lies at {3, 3}.
    EXPECT_EQ(world.parrot().to, (Cell{2, 3}));
    EXPECT_EQ(world.winner(), Winner::Nobody);
}

TEST(ChaseWorld, AFruitMakesTheSnakeLongerUpToTheMost)
{
    Tunables tunables;
    tunables.fruit_every = 0.2;
    tunables.max_fruits = 1.0;
    tunables.max_length = 4.0;
    World world{tunables, ring(), {1, 3}, Direction::Right, {5, 3}};
    // He drops one, then runs away.
    EXPECT_EQ(count(run(world, std::nullopt, std::nullopt, 0.25), Event::FruitDropped), 1);
    ASSERT_EQ(world.fruits().size(), 1U);
    EXPECT_EQ(world.fruits().front(), (Cell{5, 3}));
    const std::vector<Event> events = run(world, std::nullopt, Direction::Right, 1.5);
    EXPECT_GE(count(events, Event::FruitEaten), 1);
    run(world, Direction::Up, Direction::Up, 0.6);
    EXPECT_EQ(world.body().size(), 4U);
}

TEST(ChaseWorld, TheParrotWinsWhenTheMinuteIsOver)
{
    Tunables tunables;
    tunables.round_time = 1.0;
    World world{tunables, ring(), {1, 3}, Direction::Right, {9, 1}};
    const std::vector<Event> events = run(world, std::nullopt, std::nullopt, 1.5);
    EXPECT_EQ(events, (std::vector<Event>{Event::TimeUp}));
    EXPECT_EQ(world.winner(), Winner::Parrot);
    EXPECT_DOUBLE_EQ(world.time_left(), 0.0);
}

namespace
{

MinigameSetup for_two()
{
    MinigameSetup setup;
    setup.players = 2;
    return setup;
}

// Two players with these buttons held.
class Table
{
public:
    explicit Table(ChaseMinigame& game)
        : game_(game)
    {
    }

    void step(std::initializer_list<GameButton> snake, std::initializer_list<GameButton> parrot)
    {
        const std::array<InputFrame, 2> frames = {trackers_[0].next(held(snake)),
                                                  trackers_[1].next(held(parrot))};
        game_.step(frames, dt);
    }

private:
    static ButtonsDown held(std::initializer_list<GameButton> buttons)
    {
        ButtonsDown down{};
        for (const GameButton button : buttons)
        {
            down[static_cast<std::size_t>(button)] = true;
        }
        return down;
    }

    ChaseMinigame& game_;
    std::array<InputTracker, 2> trackers_;
};

} // namespace

TEST(ChaseSteering, TheLastPressedWayCountsWhileHeld)
{
    InputTracker tracker;
    Steering steering;
    const auto with = [&](bool up, bool left)
    {
        ButtonsDown down{};
        down[static_cast<std::size_t>(GameButton::Up)] = up;
        down[static_cast<std::size_t>(GameButton::X)] = left;
        return steering.next(tracker.next(down));
    };
    EXPECT_EQ(with(false, false), std::nullopt);
    EXPECT_EQ(with(true, false), Direction::Up);
    EXPECT_EQ(with(true, true), Direction::Left);
    EXPECT_EQ(with(true, false), Direction::Up);
    EXPECT_EQ(with(false, true), Direction::Left);
    EXPECT_EQ(with(true, true), Direction::Up);
    EXPECT_EQ(with(false, false), std::nullopt);
}

TEST(ChaseMinigame, IsOnlyForTwo)
{
    EXPECT_THROW((ChaseMinigame{KvDocument{}, MinigameSetup{}}), std::invalid_argument);
    EXPECT_TRUE(fits(info.style, for_two()));
}

TEST(ChaseMinigame, WaitsBeforeTheRoundThenBothMoveThemselves)
{
    ChaseMinigame game{KvDocument{}, for_two()};
    Table table{game};
    const Cell snake = game.world().head().to;
    const Cell parrot = game.world().parrot().to;
    for (double t = 0.0; t < 1.9; t += dt)
    {
        table.step({}, {GameButton::X, GameButton::Up});
    }
    EXPECT_EQ(game.world().head().to, snake);
    EXPECT_EQ(game.world().parrot().to, parrot);
    for (double t = 0.0; t < 1.0; t += dt)
    {
        table.step({}, {GameButton::X});
    }
    EXPECT_NE(game.world().head().to, snake);
    EXPECT_NE(game.world().parrot().to, parrot);
    EXPECT_DOUBLE_EQ(game.starts_in(), 0.0);
}

TEST(ChaseMinigame, ATappedTurnIsKeptWhileAnotherWayIsHeld)
{
    // She crawls on holding her way; a cell before a side opening the turn is tapped.
    ChaseMinigame game{KvDocument{}, for_two()};
    Table table{game};
    const std::array<GameButton, 4> buttons = {GameButton::Up, GameButton::Down, GameButton::X,
                                               GameButton::B};
    int turned = 0;
    for (int i = 0; i < 4000 && game.world().winner() == Winner::Nobody && turned == 0; ++i)
    {
        const World& world = game.world();
        const Direction ahead = world.heading();
        const Cell next = next_cell(world.head().to, ahead);
        const Direction side = ahead == Direction::Left || ahead == Direction::Right
                                   ? Direction::Down
                                   : Direction::Right;
        const bool corner_later = !world.maze().wall(next) &&
                                  world.maze().wall(next_cell(world.head().to, side)) &&
                                  !world.maze().wall(next_cell(next, side));
        const GameButton hold = buttons[static_cast<std::size_t>(ahead)];
        if (game.starts_in() > 0.0 || !corner_later)
        {
            table.step({hold}, {});
            continue;
        }
        table.step({hold, buttons[static_cast<std::size_t>(side)]}, {});
        for (double t = 0.0; t < 0.9; t += dt)
        {
            table.step({hold}, {});
        }
        EXPECT_EQ(game.world().heading(), side);
        ++turned;
    }
    EXPECT_EQ(turned, 1);
}

TEST(ChaseMinigame, TheParrotGoesOnWhenTheNextTurnIsPressedEarly)
{
    // In every maze: he runs along a corridor and holds a turn that is still a hedge.
    int tried = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        MinigameSetup setup = for_two();
        setup.seed = seed;
        ChaseMinigame game{KvDocument{}, setup};
        Table table{game};
        while (game.starts_in() > 0.0)
        {
            table.step({}, {});
        }
        const Cell start = game.world().parrot().to;
        const Maze& maze = game.world().maze();
        if (maze.wall(next_cell(start, Direction::Left)) ||
            !maze.wall(next_cell(start, Direction::Up)))
        {
            continue;
        }
        ++tried;
        table.step({}, {GameButton::X});
        table.step({}, {GameButton::X, GameButton::Up});
        for (double t = 0.0; t < 0.3; t += dt)
        {
            table.step({}, {GameButton::X, GameButton::Up});
        }
        EXPECT_NE(game.world().parrot().from, start) << seed;
        EXPECT_TRUE(game.world().parrot_looks_left());
    }
    EXPECT_GT(tried, 0);
}

TEST(ChaseMinigame, TheParrotDoesNotShakeWhenOppositeWaysAreHeld)
{
    ChaseMinigame game{KvDocument{}, for_two()};
    Table table{game};
    while (game.starts_in() > 0.0)
    {
        table.step({}, {});
    }
    const Maze& maze = game.world().maze();
    const auto run_to_the_end = [&](Direction way, std::initializer_list<GameButton> buttons)
    {
        for (int i = 0; i < 600 && !(maze.wall(next_cell(game.world().parrot().to, way)) &&
                                     game.world().parrot().from == game.world().parrot().to);
             ++i)
        {
            table.step({}, buttons);
        }
        return maze.wall(next_cell(game.world().parrot().to, way));
    };
    const Cell corner = game.world().parrot().to;
    ASSERT_FALSE(maze.wall(next_cell(corner, Direction::Left)));
    ASSERT_TRUE(run_to_the_end(Direction::Left, {GameButton::X}));
    // Right is pressed while Left is still down: he runs back to the corner and stays there.
    ASSERT_TRUE(run_to_the_end(Direction::Right, {GameButton::X, GameButton::B}));
    EXPECT_EQ(game.world().parrot().to, corner);
    for (int i = 0; i < 60; ++i)
    {
        table.step({}, {GameButton::X, GameButton::B});
        ASSERT_EQ(game.world().parrot().from, corner);
        ASSERT_EQ(game.world().parrot().to, corner);
    }
}

TEST(ChaseMinigame, CountsTheRoundsAndAStartsTheNextOne)
{
    const KvDocument config = parse_kv("[chase.game]\nround_time = 0.5\nstart_delay = 0.1\n");
    ChaseMinigame game{config, for_two()};
    Table table{game};
    while (game.world().winner() == Winner::Nobody)
    {
        table.step({}, {});
    }
    EXPECT_EQ(game.parrot_wins(), 1);
    EXPECT_EQ(game.snake_wins(), 0);
    EXPECT_EQ(game.take_events(), (std::vector<Event>{Event::TimeUp}));
    // Too early: the players still press their buttons.
    table.step({GameButton::A}, {});
    EXPECT_NE(game.world().winner(), Winner::Nobody);
    while (!game.waits_for_next())
    {
        table.step({}, {});
    }
    table.step({}, {GameButton::A});
    EXPECT_EQ(game.world().winner(), Winner::Nobody);
    EXPECT_GT(game.starts_in(), 0.0);
    EXPECT_EQ(game.parrot_wins(), 1);
    EXPECT_EQ(game.outcome(), MinigameOutcome::Playing);
}

TEST(ChaseConfig, TheShippedConfigHasTheNumbersOfTheCode)
{
    const Tunables shipped =
        read_tunables(load_kv_file(std::filesystem::path{CE_ASSETS_DIR} / "config.txt"));
    const Tunables code;
    EXPECT_DOUBLE_EQ(shipped.round_time, code.round_time);
    EXPECT_DOUBLE_EQ(shipped.start_delay, code.start_delay);
    EXPECT_DOUBLE_EQ(shipped.lives, code.lives);
    EXPECT_DOUBLE_EQ(shipped.start_length, code.start_length);
    EXPECT_DOUBLE_EQ(shipped.rest_time, code.rest_time);
    EXPECT_DOUBLE_EQ(shipped.max_fruits, code.max_fruits);
    EXPECT_DOUBLE_EQ(shipped.snake_speed, code.snake_speed);
    EXPECT_DOUBLE_EQ(shipped.parrot_speed, code.parrot_speed);
    EXPECT_DOUBLE_EQ(shipped.bump_grace, code.bump_grace);
    EXPECT_DOUBLE_EQ(shipped.openings, code.openings);
    EXPECT_DOUBLE_EQ(shipped.growth, code.growth);
    EXPECT_DOUBLE_EQ(shipped.max_length, code.max_length);
    EXPECT_DOUBLE_EQ(shipped.fruit_every, code.fruit_every);
    EXPECT_THROW(read_tunables(parse_kv("[chase.snake]\nspede = 3\n")), KvError);
}

} // namespace ce::core::chase
