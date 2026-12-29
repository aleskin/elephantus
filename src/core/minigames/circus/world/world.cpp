#include "core/minigames/circus/world/world.hpp"

#include "core/minigames/common/trick_call.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <utility>
#include <variant>

namespace ce::core::circus
{

namespace
{

std::vector<Hoop> hoops_of(const LevelData& level)
{
    std::vector<Hoop> hoops;
    for (const LevelObject& object : level.objects)
    {
        if (const Hoop* hoop = std::get_if<Hoop>(&object))
        {
            hoops.push_back(*hoop);
        }
    }
    std::sort(hoops.begin(), hoops.end(),
              [](const Hoop& a, const Hoop& b)
              {
                  return a.x < b.x;
              });
    return hoops;
}

std::optional<Podium> podium_of(const LevelData& level)
{
    for (const LevelObject& object : level.objects)
    {
        if (const Podium* podium = std::get_if<Podium>(&object))
        {
            return *podium;
        }
    }
    return std::nullopt;
}

std::vector<MicePack> mice_of(const LevelData& level)
{
    std::vector<MicePack> packs;
    for (const LevelObject& object : level.objects)
    {
        if (const Mice* mice = std::get_if<Mice>(&object))
        {
            packs.push_back(MicePack{*mice});
        }
    }
    return packs;
}

std::vector<Snack> snacks_of(const LevelData& level)
{
    std::vector<Snack> snacks;
    for (const LevelObject& object : level.objects)
    {
        if (const Food* food = std::get_if<Food>(&object))
        {
            snacks.push_back(Snack{*food});
        }
    }
    return snacks;
}

// A pack that ran past the elephant shoots off like a bullet (owner, 2026-12-24).
constexpr double run_away_boost = 12.0;

} // namespace

bool touches_hoop(const Hoop& hoop, double x, double centre_y, double radius)
{
    const double dx = x - hoop.x;
    if (std::abs(dx) >= radius)
    {
        return false;
    }
    const double half = std::sqrt(radius * radius - dx * dx);
    return centre_y - half <= hoop.bottom() || (hoop.has_ring() && centre_y + half >= hoop.top());
}

double jump_reach(const Hoop& hoop, const Tunables& tunables, double speed)
{
    // The ball touches the bottom of the ring with a different point at every x near the hoop:
    // the nearest edge is the one that counts.
    constexpr int points = 32;
    constexpr double radius = Elephant::body_radius;
    double reach = std::numeric_limits<double>::infinity();
    for (int i = 0; i <= points; ++i)
    {
        const double dx = radius * (2.0 * i / points - 1.0);
        const double room =
            tunables.jump_height + radius - std::sqrt(radius * radius - dx * dx) - hoop.bottom();
        const double from_top = std::sqrt(2.0 * std::max(0.0, room) / tunables.gravity);
        reach = std::min(reach, dx + speed * from_top);
    }
    return std::max(0.0, reach);
}

World::World(LevelData level, Tunables tunables)
    : level_(std::move(level))
    , tunables_(tunables)
    , hoops_(hoops_of(level_))
    , podium_(podium_of(level_))
    , mice_(mice_of(level_))
    , snacks_(snacks_of(level_))
    , salto_({GameButton::X, GameButton::B}, tunables_.salto_window)
    , backward_salto_({GameButton::B, GameButton::X}, tunables_.salto_window)
{
    elephant_.x = level_.start_x;
    previous_elephant_ = elephant_;
    if (level_.clown)
    {
        fight_ = ClownFight{};
        fight_->hearts = level_.clown->hearts;
        fight_->x = elephant_.x + level_.clown->ahead;
        start_stage();
    }
}

const LevelData& World::level() const
{
    return level_;
}

const Tunables& World::tunables() const
{
    return tunables_;
}

const Elephant& World::elephant() const
{
    return elephant_;
}

const Elephant& World::previous_elephant() const
{
    return previous_elephant_;
}

double World::time() const
{
    return time_;
}

const std::vector<MicePack>& World::mice() const
{
    return mice_;
}

double World::speed() const
{
    return tunables_.walk_speed + level_.speed_up * static_cast<double>(speed_ups_);
}

int World::speed_ups() const
{
    return speed_ups_;
}

bool World::finished() const
{
    return finished_;
}

bool World::failed() const
{
    return fallen() && (!fight_ || fight_->hearts == 0);
}

bool World::crying() const
{
    return crying_ > 0.0;
}

const std::optional<Knocked>& World::knocked() const
{
    return knocked_;
}

bool World::fallen() const
{
    return elephant_.state == ElephantState::Fallen;
}

const std::vector<Hoop>& World::hoops() const
{
    return hoops_;
}

const std::vector<Snack>& World::snacks() const
{
    return snacks_;
}

const std::optional<Podium>& World::podium() const
{
    return podium_;
}

const std::optional<ClownFight>& World::fight() const
{
    return fight_;
}

const Cheer& World::cheer() const
{
    return cheer_;
}

void World::hold()
{
    previous_elephant_ = elephant_;
}

std::vector<Event> World::step(const InputFrame& input, double dt)
{
    std::vector<Event> events;
    previous_elephant_ = elephant_;
    cheer_.age += dt;
    if (knocked_)
    {
        knocked_->age += dt;
    }
    if (finished_)
    {
        elephant_.greeting += dt;
        step_over(dt);
        run_away(dt);
        return events;
    }
    if (fallen())
    {
        if (fight_)
        {
            fight_->down_for += dt;
            run_away(dt);
        }
        if (fight_ && fight_->hearts > 0)
        {
            run_clown(events);
            if (input.pressed(GameButton::A))
            {
                get_up();
            }
        }
        return events;
    }
    time_ += dt;
    crying_ = std::max(0.0, crying_ - dt);
    landed_ = false;
    on_podium_ = false;
    bool forward = salto_.step(input, dt);
    bool backward = backward_salto_.step(input, dt);
    // No salto before the elephant is up on its hind legs (CEL-00073).
    if (elephant_.state == ElephantState::Standing || elephant_.state == ElephantState::Rising)
    {
        salto_.reset();
        backward_salto_.reset();
        forward = false;
        backward = false;
    }
    if (forward)
    {
        backward_salto_.reset();
    }
    else if (backward)
    {
        salto_.reset();
    }
    const bool a_held = input.held(GameButton::A);

    switch (elephant_.state)
    {
    case ElephantState::Standing:
        // A fresh press: A still held from "A - next level" does not start the walk
        // (owner, 2026-11-29).
        if (input.pressed(GameButton::A))
        {
            elephant_.state = ElephantState::Rising;
            elephant_.rise = 0.0;
        }
        break;
    case ElephantState::Rising:
        rise(a_held, dt);
        break;
    case ElephantState::Walking:
        walk(forward || backward, !forward && backward, a_held, dt, events);
        break;
    case ElephantState::Jumping:
        fly(dt, events);
        break;
    case ElephantState::Fallen:
    case ElephantState::Greeting:
        break;
    }
    if (fallen())
    {
        return events;
    }
    if (level_.street())
    {
        if (landed_ && elephant_.backward)
        {
            slow_down();
        }
        change_lane(input);
        step_over(dt);
        eat(events);
        if (fight_)
        {
            dodge(events);
            turn_clown(dt);
        }
        if (!fallen())
        {
            run_mice(dt, events);
        }
        if (fight_ && !fallen())
        {
            run_clown(events);
        }
        // Owner (2026-12-29): points for what is jumped over, as in the circus; a jump over
        // nothing brings none here.
        if (landed_ && !fallen() && salto_hoops_ > 0)
        {
            events.push_back(
                Event{EventKind::SaltoDone, salto_hoops_, salto_speed_ups_, salto_exactness_});
            const int spectators = salto_mice_ ? tunables_.exactness(0.0) : salto_exactness_;
            if (spectators > 0)
            {
                cheer_ = Cheer{spectators, elephant_.x};
            }
        }
        const bool at_the_end = !fight_ && elephant_.x >= level_.length;
        if (on_podium_ || (at_the_end && elephant_.state == ElephantState::Walking))
        {
            finish(events);
        }
        return events;
    }

    check_hoops(events);
    if (!fallen())
    {
        run_mice(dt, events);
    }
    if (fight_ && !fallen())
    {
        run_clown(events);
    }
    if (landed_ && !fallen())
    {
        if (elephant_.backward)
        {
            slow_down();
        }
        events.push_back(
            Event{EventKind::SaltoDone, salto_hoops_, salto_speed_ups_, salto_exactness_});
        if (salto_exactness_ > 0)
        {
            cheer_ = Cheer{salto_exactness_, elephant_.x};
        }
        if (salto_hoops_ == 0 && !on_podium_ && room_for_praise())
        {
            events.push_back(Event{EventKind::FreeTrick});
        }
    }
    if (on_podium_ && !fallen())
    {
        finish(events);
    }
    else if (podium_)
    {
        check_podium(events);
    }
    else if (!fight_ && !fallen() && elephant_.x >= level_.length)
    {
        finish(events);
    }
    if (!finished_ && !fallen())
    {
        call_tricks(events);
    }
    return events;
}

void World::set_tunables(const Tunables& tunables)
{
    tunables_ = tunables;
    salto_.set_window(tunables_.salto_window);
    backward_salto_.set_window(tunables_.salto_window);
}

void World::rise(bool a_held, double dt)
{
    // Owner (2026-11-30): getting up takes time. Owner (2026-12-01, CEL-00087): letting go
    // of A while getting up is not a fall: the elephant goes smoothly back onto four legs,
    // as fast as it got up. A again on the way down gets it up from there.
    const double step = tunables_.rise_time > 0.0 ? dt / tunables_.rise_time : 1.0;
    if (!a_held)
    {
        elephant_.rise -= step;
        if (elephant_.rise <= 1e-9)
        {
            elephant_.state = ElephantState::Standing;
            elephant_.rise = 0.0;
        }
        return;
    }
    elephant_.rise += step;
    if (elephant_.rise >= 1.0 - 1e-9)
    {
        elephant_.rise = 1.0;
        elephant_.state = ElephantState::Walking;
        elephant_.without_a = 0.0;
    }
}

void World::walk(bool jump, bool backward, bool a_held, double dt, std::vector<Event>& events)
{
    const double ahead = elephant_.x + speed() * dt;
    elephant_.x = clown_waits() ? std::max(elephant_.x, std::min(ahead, stop_at_clown())) : ahead;
    if (jump)
    {
        elephant_.state = ElephantState::Jumping;
        elephant_.vy = tunables_.jump_speed();
        elephant_.air_time = 0.0;
        elephant_.salto = 0.0;
        elephant_.backward = backward;
        elephant_.without_a = 0.0;
        leap_.reset();
        if (!backward)
        {
            leap_onto_clown();
        }
        salto_hoops_ = 0;
        salto_exactness_ = 0;
        salto_mice_ = false;
        salto_speed_ups_ = speed_ups();
        events.push_back(Event{EventKind::Jumped});
        return;
    }
    if (a_held || salto_.pending() || backward_salto_.pending())
    {
        elephant_.without_a = 0.0;
        return;
    }
    elephant_.without_a += dt;
    if (elephant_.without_a > tunables_.fall_grace)
    {
        if (level_.street())
        {
            // Only the mice cost an attempt here: it just gets down onto four legs and waits for A.
            elephant_.state = ElephantState::Rising;
            elephant_.rise = 1.0;
            return;
        }
        fall(EventKind::Fell, events);
    }
}

bool World::clown_waits() const
{
    return fight_ && fight_->down;
}

double World::stop_at_clown() const
{
    return podium_->x - Clown::lying_feet - Elephant::body_radius;
}

void World::leap_onto_clown()
{
    if (!clown_waits())
    {
        return;
    }
    const double way = podium_->x - elephant_.x;
    // Whatever the jump of the config is, the top is this much over the belly: with less, a step
    // of the simulation could miss it.
    constexpr double over_belly = 0.1;
    const double usual =
        (std::sqrt(2.0 * tunables_.gravity * (podium_->height + over_belly)) / tunables_.gravity) +
        std::sqrt(2.0 * over_belly / tunables_.gravity);
    // Halfway between "the same jump, only faster" and "the same speed, only higher".
    const double time = std::max(usual, std::sqrt(usual * way / speed()));
    leap_ = Leap{way / time, time};
    elephant_.vy = podium_->height / time + tunables_.gravity * time / 2.0;
}

void World::fly(double dt, std::vector<Event>& events)
{
    // Owner (2026-11-29): the salto backward is a jump in place; it does not carry the
    // elephant over a hoop, later it lets the mice run past (CEL-00057).
    if (!elephant_.backward)
    {
        elephant_.x += (leap_ ? leap_->speed : speed()) * dt;
    }
    elephant_.vy -= tunables_.gravity * dt;
    const double was_y = elephant_.y;
    elephant_.y += elephant_.vy * dt;
    elephant_.air_time += dt;
    elephant_.salto =
        std::min(1.0, elephant_.air_time / (leap_ ? leap_->time : tunables_.air_time()));

    // Landing on the podium: coming down through its top with the middle above it.
    if (podium_ && was_y >= podium_->height && elephant_.y <= podium_->height &&
        elephant_.x >= podium_->left() && elephant_.x <= podium_->right())
    {
        elephant_.y = podium_->height;
        elephant_.vy = 0.0;
        elephant_.salto = 0.0;
        elephant_.state = ElephantState::Walking;
        events.push_back(Event{EventKind::Landed});
        landed_ = true;
        on_podium_ = true;
        return;
    }
    if (elephant_.y <= 0.0)
    {
        elephant_.y = 0.0;
        elephant_.vy = 0.0;
        elephant_.salto = 0.0;
        elephant_.state = ElephantState::Walking;
        events.push_back(Event{EventKind::Landed});
        landed_ = true;
        // TODO(CEL-00053): flying over the podium onto the floor, or coming down into its side,
        // is a fall for now.
        if (podium_ && elephant_.x >= podium_->left())
        {
            fall(EventKind::Fell, events);
        }
    }
}

void World::check_hoops(std::vector<Event>& events)
{
    while (next_hoop_ < hoops_.size())
    {
        const Hoop& hoop = hoops_[next_hoop_];
        if (touches_hoop(hoop, elephant_.x, elephant_.centre_y(), Elephant::body_radius))
        {
            fall(EventKind::HoopTouched, events);
            return;
        }
        if (elephant_.x - Elephant::body_radius < hoop.x)
        {
            return;
        }
        ++next_hoop_;
        // Before this hoop speeds the elephant up: the top of the jump is counted from the speed.
        if (elephant_.state == ElephantState::Jumping || landed_)
        {
            ++salto_hoops_;
            salto_exactness_ = std::max(salto_exactness_, exactness_over(hoop));
        }
        if (level_.speed_up > 0.0)
        {
            ++speed_ups_;
        }
        events.push_back(Event{EventKind::HoopPassed});
    }
}

int World::exactness_over(const Hoop& hoop) const
{
    const double vy = landed_ ? -tunables_.jump_speed() : elephant_.vy;
    const double top = elephant_.x + speed() * vy / tunables_.gravity;
    const double reach = jump_reach(hoop, tunables_, speed());
    return tunables_.exactness(reach > 0.0 ? std::abs(top - hoop.x) / reach : 1.0);
}

void World::check_podium(std::vector<Event>& events)
{
    // The lying clown is not a wall: nobody runs into him.
    if (finished_ || fallen() || fight_)
    {
        return;
    }
    // TODO(CEL-00053): running into the side of the podium is a fall for now.
    const bool in_front = elephant_.x < podium_->left();
    const bool reaches = elephant_.x + Elephant::body_radius > podium_->left();
    if (in_front && reaches && elephant_.y < podium_->height)
    {
        fall(EventKind::PodiumHit, events);
    }
}

void World::run_mice(double dt, std::vector<Event>& events)
{
    run_away(dt);
    for (MicePack& pack : mice_)
    {
        if (pack.state == PackState::Waiting && elephant_.x >= pack.mice.x)
        {
            pack.state = PackState::Running;
            pack.front = elephant_.x - pack.mice.behind;
            pack.speed = speed() + pack.mice.gain;
            if (fight_ && level_.clown->stages[fight_->stage].mice_on_his_lane)
            {
                pack.mice.lane = elephant_.lane;
            }
            events.push_back(Event{EventKind::MiceRun});
            continue;
        }
        if (pack.state != PackState::Running)
        {
            continue;
        }
        const double middle_was = pack.front - Mice::length / 2.0;
        pack.front += pack.speed * dt;
        const bool under = pack.front > elephant_.x - Elephant::body_radius &&
                           pack.back() < elephant_.x + Elephant::body_radius;
        const bool here = !pack.mice.lane || on_lane(elephant_.across, *pack.mice.lane);
        if (under && here && elephant_.y < Mice::height)
        {
            if (level_.street() && fight_)
            {
                // They have done their work and miss the clown: the stage from the start.
                pack.state = PackState::Fled;
                hurt(EventKind::MiceHit, events);
                if (!fallen())
                {
                    // As fast as the first time: no harder for a child who made a mistake.
                    speed_ups_ = fight_->stage_speed_ups;
                    start_stage();
                }
                return;
            }
            fall(EventKind::MiceHit, events);
            return;
        }
        if (middle_was < previous_elephant_.x && pack.front - Mice::length / 2.0 >= elephant_.x)
        {
            const bool over = here && elephant_.state == ElephantState::Jumping;
            salto_hoops_ += over ? 1 : 0;
            salto_mice_ = salto_mice_ || (over && level_.street());
        }
        if (pack.back() >= elephant_.x + Elephant::body_radius)
        {
            pack.state = PackState::Gone;
            events.push_back(Event{EventKind::MicePassed});
        }
    }
}

void World::run_away(double dt)
{
    for (MicePack& pack : mice_)
    {
        if (pack.state == PackState::Gone || pack.state == PackState::Fled)
        {
            pack.speed += run_away_boost * dt;
            pack.front += pack.speed * dt;
        }
    }
}

void World::slow_down()
{
    speed_ups_ = std::max(0, speed_ups_ - tunables_.backward_slowdown_steps());
}

void World::change_lane(const InputFrame& input)
{
    if (elephant_.on_two_legs())
    {
        const int step =
            (input.pressed(GameButton::Up) ? 1 : 0) - (input.pressed(GameButton::Down) ? 1 : 0);
        elephant_.lane = std::clamp(elephant_.lane + step, near_lane, far_lane);
    }
}

void World::step_over(double dt)
{
    const double way = tunables_.lane_time > 0.0 ? dt / tunables_.lane_time : 2.0;
    // Jumping onto the lying clown it lands on him, whatever its lane is.
    const double to = leap_ ? fight_->across : static_cast<double>(elephant_.lane);
    const double left = to - elephant_.across;
    elephant_.across += std::clamp(left, -way, way);
}

void World::eat(std::vector<Event>& events)
{
    for (Snack& snack : snacks_)
    {
        const Food& food = snack.food;
        // Halfway to the next lane its food is within reach already.
        const bool same_lane = on_lane(elephant_.across, food.lane);
        const bool in_reach = !food.hangs || elephant_.y > 0.0;
        const double up = food.height(tunables_.jump_height) - elephant_.centre_y();
        if (!snack.eaten && same_lane && in_reach &&
            std::hypot(food.x - elephant_.x, up) <= Food::reach)
        {
            snack.eaten = true;
            // The third level is speed (owner, 2026-12-29); after every bite, as after a hoop in
            // the circus - TODO(CEL-00173).
            speed_ups_ += level_.speed_up > 0.0 ? 1 : 0;
            events.push_back(Event{EventKind::FoodEaten});
        }
    }
}

void World::dodge(std::vector<Event>& events)
{
    while (next_hoop_ < hoops_.size())
    {
        const Hoop& hoop = hoops_[next_hoop_];
        const bool here = hoop.lane && on_lane(elephant_.across, *hoop.lane);
        if (previous_elephant_.x < hoop.x && elephant_.x >= hoop.x)
        {
            // Right over it: what the elephant does later in the air changes nothing.
            if (here && elephant_.state == ElephantState::Jumping)
            {
                ++salto_hoops_;
                salto_exactness_ = std::max(salto_exactness_, exactness_over(hoop));
            }
        }
        if (here && touches_hoop(hoop, elephant_.x, elephant_.centre_y(), Elephant::body_radius))
        {
            knocked_ = Knocked{hoop};
            hoops_.erase(hoops_.begin() + static_cast<std::ptrdiff_t>(next_hoop_));
            --fight_->thrown;
            hurt(EventKind::HoopTouched, events);
            return;
        }
        if (elephant_.x - Elephant::body_radius < hoop.x)
        {
            return;
        }
        ++next_hoop_;
        speed_ups_ += level_.speed_up > 0.0 ? 1 : 0;
        events.push_back(Event{EventKind::HoopPassed});
    }
}

void World::hurt(EventKind why, std::vector<Event>& events)
{
    if (fight_->hearts <= 1)
    {
        fall(why, events);
        return;
    }
    --fight_->hearts;
    salto_hoops_ = 0; // not jumped over after all
    salto_exactness_ = 0;
    salto_mice_ = false;
    crying_ = tunables_.cry_time;
    events.push_back(Event{why});
    events.push_back(Event{EventKind::HeartLost});
}

void World::turn_clown(double dt)
{
    ClownFight& fight = *fight_;
    if (fight.down)
    {
        return;
    }
    const bool mice_on_their_way = std::ranges::any_of(
        mice_,
        [](const MicePack& pack)
        {
            return pack.state == PackState::Running || pack.state == PackState::Gone;
        });
    if (!mice_on_their_way && elephant_.lane != middle_lane)
    {
        fight.side = elephant_.lane == far_lane ? 0.5 : -0.5;
    }
    const double way = dt / tunables_.clown_lane_time;
    fight.across += std::clamp(fight.side - fight.across, -way, way);
}

void World::run_clown(std::vector<Event>& events)
{
    const Clown& clown = *level_.clown;
    ClownFight& fight = *fight_;
    if (fight.down)
    {
        return;
    }
    fight.x = elephant_.x + clown.ahead;
    // The mice jumped well are on their way to his leg: he throws nothing more.
    const bool mice_coming = std::any_of(mice_.begin(), mice_.end(),
                                         [](const MicePack& pack)
                                         {
                                             return pack.state == PackState::Gone;
                                         });
    while (!mice_coming && fight.first_throw + fight.thrown < hoops_.size() &&
           elephant_.x >= hoops_[fight.first_throw + fight.thrown].x - clown.reach)
    {
        if (level_.street())
        {
            hoops_[fight.first_throw + fight.thrown].lane = elephant_.lane;
        }
        ++fight.thrown;
        events.push_back(Event{EventKind::ClownThrow});
    }
    const bool hit =
        std::erase_if(mice_,
                      [&fight](const MicePack& pack)
                      {
                          return pack.state == PackState::Gone && pack.front >= fight.x;
                      }) > 0;
    if (!hit)
    {
        return;
    }
    // A hit leg ends the throwing of the stage: what he has not thrown yet is never thrown.
    hoops_.resize(fight.first_throw + fight.thrown);
    next_hoop_ = std::min(next_hoop_, hoops_.size());
    next_call_ = std::min(next_call_, hoops_.size());
    ++fight.legs;
    events.push_back(Event{EventKind::ClownHit});
    if (fight.stage + 1 < clown.stages.size())
    {
        ++fight.stage;
        start_stage();
        return;
    }
    fight.down = true;
    std::erase_if(mice_,
                  [](const MicePack& pack)
                  {
                      return pack.state != PackState::Fled;
                  });
    // Owner (2026-12-26): he just falls, and only the jump onto him is left.
    hoops_.resize(next_hoop_);
    next_call_ = hoops_.size();
    podium_ = clown.lying_at(fight.x);
    events.push_back(Event{EventKind::ClownFell});
}

void World::start_stage()
{
    drop_far_hoops();
    fight_->first_throw = hoops_.size();
    fight_->on_floor = 0;
    fight_->stage_speed_ups = speed_ups_;
    lay_out_stage(elephant_.x, std::nullopt);
}

void World::drop_far_hoops()
{
    // The hoops of the stages before stay where they were thrown, while they can be seen.
    constexpr double kept_behind = 30.0;
    std::erase_if(hoops_,
                  [this](const Hoop& hoop)
                  {
                      return hoop.x < elephant_.x - kept_behind;
                  });
}

void World::lay_out_stage(double from, std::optional<Hoop> reused)
{
    ClownFight& fight = *fight_;
    const ClownStage& stage = level_.clown->stages[fight.stage];
    fight.thrown = reused ? 1 : 0;
    for (std::size_t i = 0; i < stage.throws.size(); ++i)
    {
        Hoop hoop;
        hoop.x = from + stage.throws[i];
        hoop.look = std::string{pick_hoop_look(level_.seed, fight.stage * 32 + i)};
        hoops_.push_back(i == 0 && reused ? *reused : hoop);
    }
    next_hoop_ = fight.first_throw;
    next_call_ = fight.first_throw;
    Mice mice = stage.mice;
    mice.x += from;
    std::erase_if(mice_,
                  [](const MicePack& pack)
                  {
                      return pack.state == PackState::Waiting || pack.state == PackState::Running;
                  });
    mice_.push_back(MicePack{mice});
}

double World::run_up() const
{
    return speed() * (tunables_.call_lead + tunables_.air_time() / 2.0) + Elephant::body_radius;
}

void World::get_up()
{
    ClownFight& fight = *fight_;
    Elephant fresh;
    fresh.x = elephant_.x;
    fresh.state = ElephantState::Rising;
    elephant_ = fresh;
    previous_elephant_ = elephant_;
    salto_.reset();
    backward_salto_.reset();
    salto_hoops_ = 0;
    speed_ups_ = fight.stage_speed_ups;
    fight.down_for = 0.0;
    if (fight.down)
    {
        // Down already: only the jump onto him again. Fell on him - he crawls away.
        if (elephant_.x >= podium_->left())
        {
            podium_ = level_.clown->lying_at(elephant_.x + level_.clown->ahead);
        }
        next_call_ = hoops_.size();
        fight.on_floor = hoops_.size();
        return;
    }
    // What he has thrown stays on the floor. The elephant walks past what it ran into; what lies
    // farther ahead is the first throw of the stage again.
    hoops_.resize(fight.first_throw + fight.thrown);
    std::optional<Hoop> reused;
    while (!hoops_.empty() && hoops_.back().x >= elephant_.x + run_up())
    {
        reused = hoops_.back();
        hoops_.pop_back();
    }
    drop_far_hoops();
    fight.first_throw = hoops_.size();
    fight.on_floor = hoops_.size() + (reused ? 1 : 0);
    const double first = level_.clown->stages[fight.stage].throws.empty()
                             ? 0.0
                             : level_.clown->stages[fight.stage].throws.front();
    lay_out_stage(reused ? reused->x - first : elephant_.x, reused);
}

void World::finish(std::vector<Event>& events)
{
    finished_ = true;
    elephant_.state = ElephantState::Greeting;
    elephant_.vy = 0.0;
    elephant_.salto = 0.0;
    elephant_.greeting = 0.0;
    events.push_back(Event{EventKind::LevelFinished});
}

void World::call_tricks(std::vector<Event>& events)
{
    // The jump onto the lying clown has no best moment: no hurry until the elephant walks.
    if (clown_waits() && elephant_.state != ElephantState::Walking)
    {
        return;
    }
    const std::size_t places = hoops_.size() + (podium_ ? 1 : 0);
    const int calls = calls_due(next_call_, places, elephant_.x, speed(), tunables_.call_lead,
                                [this](std::size_t i)
                                {
                                    return take_off(i);
                                });
    events.insert(events.end(), static_cast<std::size_t>(calls), Event{EventKind::TrickCall});
}

bool World::room_for_praise() const
{
    const std::size_t places = hoops_.size() + (podium_ ? 1 : 0);
    return next_call_ >= places ||
           room_before_call(elephant_.x, speed(), take_off(next_call_), tunables_.call_lead,
                            tunables_.praise_room);
}

double World::take_off(std::size_t i) const
{
    // Over a hoop: the top of the jump right above it. Onto the podium: coming down onto
    // its middle. Onto the lying clown: from his shoes, where the elephant waits.
    if (i < hoops_.size())
    {
        return hoops_[i].x - speed() * tunables_.air_time() / 2.0;
    }
    if (clown_waits())
    {
        return std::max(elephant_.x, stop_at_clown());
    }
    return podium_->x - speed() * tunables_.time_down_to(podium_->height);
}

void World::fall(EventKind why, std::vector<Event>& events)
{
    elephant_.state = ElephantState::Fallen;
    elephant_.y = 0.0;
    elephant_.vy = 0.0;
    elephant_.salto = 0.0;
    events.push_back(Event{why});
    if (fight_)
    {
        --fight_->hearts;
        fight_->down_for = 0.0;
        for (MicePack& pack : mice_)
        {
            // Owner (2026-12-26): mice jumped well still hit the clown, whatever happens next.
            pack.state = pack.state == PackState::Running ? PackState::Fled : pack.state;
        }
        events.push_back(Event{EventKind::HeartLost});
    }
}

} // namespace ce::core::circus
