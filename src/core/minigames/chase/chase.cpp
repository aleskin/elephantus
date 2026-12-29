#include "core/minigames/chase/chase.hpp"

#include "core/minigames/chase/settings/config.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

namespace ce::core::chase
{

namespace
{

// Whoever hits Space or the A of a gamepad in the heat of the round still sees how it ended.
constexpr double deaf_time = 1.0;

struct Way
{
    GameButton button;
    Direction direction;
};

constexpr std::array<Way, 4> ways = {{
    {GameButton::Up, Direction::Up},
    {GameButton::Down, Direction::Down},
    {GameButton::X, Direction::Left},
    {GameButton::B, Direction::Right},
}};

const MinigameSetup& for_two(const MinigameSetup& setup)
{
    if (setup.players != 2)
    {
        throw std::invalid_argument("chase is played by two");
    }
    return setup;
}

std::uint64_t next_seed(Dice& seeds)
{
    return static_cast<std::uint64_t>(seeds.roll(1'000'000'000));
}

} // namespace

const MinigameInfo info{"chase", PlayStyle::Together, &check_config, false};

std::optional<Direction> pressed_way(const InputFrame& input)
{
    for (const Way& way : ways)
    {
        if (input.pressed(way.button))
        {
            return way.direction;
        }
    }
    return std::nullopt;
}

std::optional<Direction> Steering::next(const InputFrame& input)
{
    if (const std::optional<Direction> pressed = pressed_way(input))
    {
        last_ = pressed;
    }
    std::optional<Direction> held;
    bool last_held = false;
    for (const Way& way : ways)
    {
        if (input.held(way.button))
        {
            held = way.direction;
        }
    }
    for (const Way& way : ways)
    {
        last_held = last_held || (last_ == way.direction && input.held(way.button));
    }
    if (!last_held)
    {
        last_ = held;
    }
    return last_;
}

ChaseMinigame::ChaseMinigame(const KvDocument& config, const MinigameSetup& setup)
    : tunables_(read_tunables(config))
    , seeds_(for_two(setup).seed)
    , world_(tunables_, next_seed(seeds_))
    , starts_in_(tunables_.start_delay)
{
}

const World& ChaseMinigame::world() const
{
    return world_;
}

double ChaseMinigame::starts_in() const
{
    return starts_in_;
}

bool ChaseMinigame::waits_for_next() const
{
    return world_.winner() != Winner::Nobody && over_for_ >= deaf_time;
}

int ChaseMinigame::snake_wins() const
{
    return snake_wins_;
}

int ChaseMinigame::parrot_wins() const
{
    return parrot_wins_;
}

std::vector<Event> ChaseMinigame::take_events()
{
    return std::exchange(events_, {});
}

const MinigameInfo& ChaseMinigame::info() const
{
    return chase::info;
}

void ChaseMinigame::step(std::span<const InputFrame> players, double dt)
{
    const InputFrame snake = players.size() > snake_player ? players[snake_player] : InputFrame{};
    const InputFrame parrot =
        players.size() > parrot_player ? players[parrot_player] : InputFrame{};
    if (const std::optional<Direction> turn = pressed_way(snake))
    {
        snake_turn_ = turn;
    }
    const std::optional<Direction> flight = parrot_way(parrot);
    if (world_.winner() != Winner::Nobody)
    {
        over_for_ += dt;
        if (waits_for_next() && (snake.pressed(GameButton::A) || parrot.pressed(GameButton::A)))
        {
            start_round();
        }
        return;
    }
    if (starts_in_ > 0.0)
    {
        starts_in_ = std::max(0.0, starts_in_ - dt);
        return;
    }
    const std::vector<Event> events = world_.step(snake_turn_, flight, dt);
    snake_turn_.reset(); // the world remembers it until the corner
    events_.insert(events_.end(), events.begin(), events.end());
    snake_wins_ += world_.winner() == Winner::Snake ? 1 : 0;
    parrot_wins_ += world_.winner() == Winner::Parrot ? 1 : 0;
}

MinigameOutcome ChaseMinigame::outcome() const
{
    return MinigameOutcome::Playing;
}

int ChaseMinigame::points(int /*player*/) const
{
    return 0;
}

void ChaseMinigame::apply_config(const KvDocument& config)
{
    tunables_ = read_tunables(config);
}

std::optional<Direction> ChaseMinigame::parrot_way(const InputFrame& input)
{
    const std::optional<Direction> last = parrot_.next(input);
    const Walker& parrot = world_.parrot();
    const auto open = [&](Direction direction)
    {
        return !world_.maze().wall(next_cell(parrot.to, direction));
    };
    if (!last || open(*last))
    {
        return last;
    }
    const bool stands = parrot.from == parrot.to;
    for (const Way& way : ways)
    {
        const bool goes_on = stands ? way.direction != opposite(*last)
                                    : next_cell(parrot.from, way.direction) == parrot.to;
        if (goes_on && input.held(way.button) && open(way.direction))
        {
            return way.direction;
        }
    }
    return last;
}

void ChaseMinigame::start_round()
{
    world_ = World{tunables_, next_seed(seeds_)};
    starts_in_ = tunables_.start_delay;
    over_for_ = 0.0;
    snake_turn_.reset();
}

} // namespace ce::core::chase
