#include "core/minigames/snake/world/world.hpp"

#include "core/minigames/common/trick_call.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace ce::core::snake
{

namespace
{

bool is_move(Pose pose)
{
    return pose == Pose::FlyTogether || pose == Pose::ParrotUp || pose == Pose::Ducked;
}

Span lifted(Span span, double y)
{
    return {span.bottom + y, span.top + y};
}

// Who of the pair runs into something standing from `left` to `right`. The pair runs in
// as one: once anything touches, everyone at the height of the thing is in it.
template <typename Blocks>
Who who_touches(const Pair& pair, double left, double right, Blocks blocks)
{
    const bool snake_in = blocks(snake_span(pair));
    const bool parrot_in = blocks(parrot_span(pair));
    const bool snake_touches = snake_in && pair.x + Pair::snake_length / 2.0 > left &&
                               pair.x - Pair::snake_length / 2.0 < right;
    const bool parrot_touches = parrot_in && pair.x + Pair::parrot_width / 2.0 > left &&
                                pair.x - Pair::parrot_width / 2.0 < right;
    if (!snake_touches && !parrot_touches)
    {
        return Who::Nobody;
    }
    if (snake_in && parrot_in)
    {
        return Who::Both;
    }
    return snake_in ? Who::Snake : Who::Parrot;
}

} // namespace

Span snake_span(const Pair& pair)
{
    switch (pair.pose)
    {
    case Pose::FlyTogether:
        return lifted({0.0, 0.3}, pair.y);
    case Pose::Pressed:
    case Pose::ParrotUp:
    case Pose::Ducked:
        return lifted({0.0, 0.2}, pair.y);
    case Pose::Normal:
    case Pose::WingsOpen:
        break;
    }
    return lifted({0.0, 0.45}, pair.y);
}

Span parrot_span(const Pair& pair)
{
    switch (pair.pose)
    {
    case Pose::Normal:
        break;
    case Pose::WingsOpen:
        return lifted({0.55, 1.1}, pair.y);
    case Pose::Pressed:
        return lifted({0.2, 0.75}, pair.y);
    case Pose::FlyTogether:
        return lifted({0.3, 0.85}, pair.y);
    case Pose::ParrotUp:
        return lifted({0.65, 1.2}, pair.y + pair.parrot_lift);
    case Pose::Ducked:
        return lifted({0.2, 0.6}, pair.y);
    }
    return lifted({0.45, 1.0}, pair.y);
}

World::World(LevelData level, Tunables tunables)
    : level_(std::move(level))
    , tunables_(tunables)
{
    pair_.x = level_.start_x;
    previous_pair_ = pair_;
}

const LevelData& World::level() const
{
    return level_;
}

const Tunables& World::tunables() const
{
    return tunables_;
}

const Pair& World::pair() const
{
    return pair_;
}

const Pair& World::previous_pair() const
{
    return previous_pair_;
}

double World::time() const
{
    return time_;
}

double World::speed() const
{
    return tunables_.crawl_speed + level_.speed_up * speed_ups_;
}

int World::speed_ups() const
{
    return speed_ups_;
}

bool World::finished() const
{
    return pair_.state == PairState::Greeting;
}

bool World::failed() const
{
    return pair_.state == PairState::Hit;
}

std::vector<Event> World::step(const InputFrame& input, double dt)
{
    previous_pair_ = pair_;
    time_ += dt;
    std::vector<Event> events;
    switch (pair_.state)
    {
    case PairState::Hit:
    case PairState::Greeting:
        pair_.state_time += dt;
        return events;
    case PairState::Apart:
    case PairState::Joining:
        join(input, dt, events);
        return events;
    case PairState::Together:
        break;
    }

    pair_.state_time += dt;
    press(input, events);
    pair_.moving = true;
    pair_.x += speed() * dt;
    pose_step(dt);
    check_a(input, dt, events);
    if (pair_.state != PairState::Together)
    {
        return events;
    }
    check_podium(events);
    if (pair_.state != PairState::Together)
    {
        return events;
    }
    check_obstacles(events);
    if (pair_.state != PairState::Together)
    {
        return events;
    }
    const double length =
        pair_.pose == Pose::FlyTogether ? tunables_.fly_time : tunables_.move_time;
    if (is_move(pair_.pose) && pair_.pose_time >= length)
    {
        end_move(events);
    }
    else if ((pair_.pose == Pose::WingsOpen || pair_.pose == Pose::Pressed) &&
             pair_.pose_time > tunables_.combo_window)
    {
        pair_.pose = Pose::Normal;
        pair_.pose_time = 0.0;
    }
    if (!level_.podium && pair_.x >= level_.length)
    {
        finish(events);
    }
    if (pair_.state == PairState::Together)
    {
        call_tricks(events);
    }
    return events;
}

void World::hold()
{
    previous_pair_ = pair_;
}

void World::set_tunables(const Tunables& tunables)
{
    tunables_ = tunables;
}

void World::join(const InputFrame& input, double dt, std::vector<Event>& events)
{
    if (pair_.state == PairState::Apart)
    {
        if (input.pressed(GameButton::A))
        {
            pair_.state = PairState::Joining;
            pair_.state_time = 0.0;
        }
        return;
    }
    if (!input.held(GameButton::A))
    {
        // TODO(CEL-00092): let go while joining - back apart, no harm done.
        pair_.state = PairState::Apart;
        pair_.state_time = 0.0;
        return;
    }
    pair_.state_time += dt;
    if (pair_.state_time >= tunables_.join_time)
    {
        pair_.state = PairState::Together;
        pair_.state_time = 0.0;
        events.push_back({EventKind::Joined});
    }
}

void World::check_a(const InputFrame& input, double dt, std::vector<Event>& events)
{
    // Owner (2026-12-02): let go of A while crawling - a loss, like the elephant: the parrot
    // falls off the snake. A move, or the first press of one, does not need A.
    if (input.held(GameButton::A) || pair_.pose != Pose::Normal)
    {
        pair_.without_a = 0.0;
        return;
    }
    pair_.without_a += dt;
    if (pair_.without_a > tunables_.fall_grace)
    {
        pair_.fell_off = true;
        hit(Who::Parrot, events);
    }
}

void World::press(const InputFrame& input, std::vector<Event>& events)
{
    const bool up = input.pressed(GameButton::Up);
    const bool down = input.pressed(GameButton::Down);
    switch (pair_.pose)
    {
    case Pose::Normal:
        if (up || down)
        {
            pair_.pose = up ? Pose::WingsOpen : Pose::Pressed;
            pair_.pose_time = 0.0;
        }
        return;
    case Pose::WingsOpen:
        if (up || down)
        {
            start_move(up ? Pose::FlyTogether : Pose::ParrotUp, events);
        }
        return;
    case Pose::Pressed:
        if (up || down)
        {
            // Owner (2026-12-16): down, up is the same move as up, down - only the order differs.
            start_move(down ? Pose::Ducked : Pose::ParrotUp, events);
        }
        return;
    case Pose::FlyTogether:
    case Pose::ParrotUp:
    case Pose::Ducked:
        return;
    }
}

void World::start_move(Pose pose, std::vector<Event>& events)
{
    pair_.pose = pose;
    pair_.pose_time = 0.0;
    move_obstacles_ = 0;
    move_speed_ups_ = speed_ups_;
    events.push_back({EventKind::MoveStarted, pose});
}

void World::pose_step(double dt)
{
    pair_.pose_time += dt;
    if (pair_.pose == Pose::FlyTogether)
    {
        const double total = tunables_.fly_time;
        const double t = std::min(pair_.pose_time, total);
        pair_.y = 4.0 * tunables_.fly_height * t * (total - t) / (total * total);
    }
    if (pair_.pose == Pose::ParrotUp)
    {
        const double t = std::min(pair_.pose_time, tunables_.move_time) / tunables_.move_time;
        pair_.parrot_lift = Pair::parrot_hop * std::sin(std::numbers::pi * t);
    }
    else
    {
        pair_.parrot_lift = 0.0;
    }
}

void World::end_move(std::vector<Event>& events)
{
    const Pose pose = std::exchange(pair_.pose, Pose::Normal);
    pair_.pose_time = 0.0;
    pair_.parrot_lift = 0.0;
    if (pose == Pose::FlyTogether)
    {
        pair_.y = 0.0;
        events.push_back({EventKind::Landed});
    }
    events.push_back({EventKind::MoveDone, pose, Who::Nobody, move_obstacles_, move_speed_ups_});
    if (move_obstacles_ == 0 && room_for_praise())
    {
        events.push_back({EventKind::FreeTrick, pose});
    }
}

void World::check_obstacles(std::vector<Event>& events)
{
    for (std::size_t i = next_obstacle_; i < level_.obstacles.size(); ++i)
    {
        const Obstacle& obstacle = level_.obstacles[i];
        if (obstacle.left() > pair_.x + Pair::snake_length / 2.0)
        {
            break;
        }
        const Who who = who_touches(pair_, obstacle.left(), obstacle.right(),
                                    [&obstacle](Span body)
                                    {
                                        return obstacle.blocks(body);
                                    });
        if (who != Who::Nobody)
        {
            hit(who, events);
            return;
        }
    }
    while (next_obstacle_ < level_.obstacles.size() &&
           level_.obstacles[next_obstacle_].right() < pair_.x - Pair::snake_length / 2.0)
    {
        ++next_obstacle_;
        if (level_.speed_up > 0.0)
        {
            ++speed_ups_;
        }
        if (is_move(pair_.pose))
        {
            ++move_obstacles_;
        }
        events.push_back({EventKind::ObstaclePassed});
    }
}

void World::check_podium(std::vector<Event>& events)
{
    if (!level_.podium)
    {
        return;
    }
    const Podium& podium = *level_.podium;
    const bool coming_down =
        pair_.pose == Pose::FlyTogether && pair_.pose_time > tunables_.fly_time / 2.0;
    if (coming_down && pair_.y <= podium.height && pair_.x >= podium.left() &&
        pair_.x <= podium.right())
    {
        pair_.y = podium.height;
        events.push_back({EventKind::Landed});
        events.push_back({EventKind::MoveDone, Pose::FlyTogether, Who::Nobody, move_obstacles_,
                          move_speed_ups_});
        pair_.pose = Pose::Normal;
        pair_.pose_time = 0.0;
        finish(events);
        return;
    }
    const Who who = who_touches(pair_, podium.left(), podium.right(),
                                [&podium](Span body)
                                {
                                    return overlaps(body, {0.0, podium.height});
                                });
    if (who != Who::Nobody)
    {
        hit(who, events);
        return;
    }
    if (pair_.x - Pair::snake_length / 2.0 > podium.right())
    {
        // TODO(CEL-00092): past the pedestal - for now like the elephant: a miss.
        hit(Who::Both, events);
    }
}

void World::hit(Who who, std::vector<Event>& events)
{
    pair_.state = PairState::Hit;
    pair_.state_time = 0.0;
    pair_.hit = who;
    pair_.moving = false;
    events.push_back({EventKind::Hit, pair_.pose, who});
}

void World::call_tricks(std::vector<Event>& events)
{
    const std::size_t places = level_.obstacles.size() + (level_.podium ? 1 : 0);
    while (next_call_ < places)
    {
        const TrickCall call =
            check_trick_call(pair_.x, speed(), take_off(next_call_), tunables_.call_lead);
        if (call == TrickCall::Wait)
        {
            return;
        }
        if (call == TrickCall::Now)
        {
            events.push_back({EventKind::TrickCall});
        }
        ++next_call_;
    }
}

bool World::room_for_praise() const
{
    const std::size_t places = level_.obstacles.size() + (level_.podium ? 1 : 0);
    return next_call_ >= places ||
           room_before_call(pair_.x, speed(), take_off(next_call_), tunables_.call_lead,
                            tunables_.praise_room);
}

double World::take_off(std::size_t i) const
{
    // At an obstacle: the middle of the move right at it. Onto the pedestal: up, up coming
    // down onto its middle.
    if (i < level_.obstacles.size())
    {
        const Obstacle& obstacle = level_.obstacles[i];
        const double length =
            obstacle.place == Place::Low ? tunables_.fly_time : tunables_.move_time;
        return obstacle.x - speed() * length / 2.0;
    }
    const Podium& podium = *level_.podium;
    const double down = std::sqrt(std::max(0.0, 1.0 - podium.height / tunables_.fly_height));
    return podium.x - speed() * tunables_.fly_time * (1.0 + down) / 2.0;
}

void World::finish(std::vector<Event>& events)
{
    pair_.state = PairState::Greeting;
    pair_.state_time = 0.0;
    pair_.moving = false;
    events.push_back({EventKind::LevelFinished});
}

} // namespace ce::core::snake
