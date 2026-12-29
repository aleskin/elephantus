#pragma once

#include "core/input/input_frame.hpp"
#include "core/minigames/common/campaign.hpp"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ce::core
{

enum class RunPhase
{
    Playing,
    LevelFailed,      // a fall: minus an attempt, a pause, then the same level again
    LevelComplete,    // on the podium: A goes to the next level
    CampaignComplete, // the last level is finished: the points are shown, A ends the mini-game
    GameOver,         // no attempts left: the points are shown, A ends the mini-game
    Done,
};

// Points just won, for the "+10" that flies up over the hero (owner, 2026-12-22, CEL-00137).
struct PointsGain
{
    int points = 0;
    double age = 0.0; // seconds since it was won
};

// How long a "+10" stays on the screen.
inline constexpr double points_gain_time = 1.2;

// A mini-game run from the first level to the last, shared by the mini-games with levels
// (owner, 2026-11-27, 2026-11-28, 2026-12-02): a fall takes an attempt and the same level
// starts over; the podium leads to the next level; no attempts left or the last level done -
// the points are the result. The points of a level count only once the hero is on the podium
// (owner, 2026-12-22, CEL-00137): until then they are the level's points, a fall burns them,
// the podium adds them to the run's total.
//
// Rules gives the mini-game:
//   types World, LevelData, Tunables, Event;
//   static LevelData load_level(const std::filesystem::path&);
//   static int points(const Event&, const Tunables&);  - points the event brings
//   static bool finished(const Event&);                - the level is done
//   static constexpr bool endless;                     - a failed level costs no attempt
// World: World(LevelData, Tunables), hold(), step(InputFrame, dt) -> std::vector<Event>,
//   failed(), level(), set_tunables(Tunables).
// Tunables: attempt_count(), restart_delay.
template <typename Rules> class LevelGame
{
public:
    using World = typename Rules::World;
    using LevelData = typename Rules::LevelData;
    using Tunables = typename Rules::Tunables;
    using Event = typename Rules::Event;
    using LevelLoader = std::function<LevelData(const std::filesystem::path&)>;

    // record: the best points ever, from the records file; only shown.
    explicit LevelGame(Campaign campaign, LevelLoader loader = Rules::load_level,
                       Tunables tunables = {}, int record = 0)
        : campaign_(std::move(campaign))
        , loader_(std::move(loader))
        , tunables_(tunables)
        , world_(first_level(campaign_, loader_), tunables_)
        , attempt_count_(tunables_.attempt_count())
        , record_(record)
    {
    }

    RunPhase phase() const
    {
        return phase_;
    }
    std::size_t level_index() const
    {
        return level_index_;
    }
    std::size_t level_count() const
    {
        return campaign_.levels.size();
    }
    const World& world() const
    {
        return world_;
    }

    // Points of the finished levels: the run's total.
    int score() const
    {
        return score_;
    }
    // Points of this level so far; they join the total on the podium, a fall burns them.
    int level_score() const
    {
        return level_score_;
    }
    // Points won lately, newest last.
    const std::vector<PointsGain>& gains() const
    {
        return gains_;
    }
    // 1 for the first attempt; every fall starts the next one.
    int attempt() const
    {
        return attempt_;
    }
    int attempt_count() const
    {
        return attempt_count_;
    }
    // Attempts after this one.
    int attempts_left() const
    {
        return attempt_count_ - attempt_;
    }
    // No attempts to count: a failed level just starts over.
    static constexpr bool endless()
    {
        return Rules::endless;
    }
    // The result of this run: the points of the finished levels.
    int best() const
    {
        return score_;
    }
    // The best points ever: the records file or this run, whichever is more.
    int record() const
    {
        return std::max(record_, score_);
    }

    // The finished levels of this run brought more than anybody ever had.
    bool record_beaten() const
    {
        return score_ > record_;
    }

    std::vector<Event> step(const InputFrame& input, double dt)
    {
        const bool a = input.pressed(GameButton::A);
        age_gains(dt);
        world_.hold();
        switch (phase_)
        {
        case RunPhase::Playing:
            break;
        case RunPhase::LevelFailed:
            // The world goes on, so the sad pose can play out.
            world_.step(input, dt);
            failed_for_ += dt;
            if (failed_for_ >= tunables_.restart_delay)
            {
                if (Rules::endless || attempts_left() > 0)
                {
                    attempt_ += Rules::endless ? 0 : 1;
                    restart_level();
                }
                else
                {
                    phase_ = RunPhase::GameOver;
                }
            }
            return {};
        case RunPhase::LevelComplete:
            world_.step(input, dt);
            if (a)
            {
                // TODO(CEL-00012): what happens after a level is Polina's call; for now A
                // moves on.
                next_level();
            }
            return {};
        case RunPhase::CampaignComplete:
            world_.step(input, dt);
            if (a)
            {
                phase_ = RunPhase::Done;
            }
            return {};
        case RunPhase::GameOver:
            if (a)
            {
                phase_ = RunPhase::Done;
            }
            return {};
        case RunPhase::Done:
            return {};
        }

        std::vector<Event> events = world_.step(input, dt);
        bool finished = false;
        for (const Event& event : events)
        {
            const int points = Rules::points(event, tunables_);
            if (points > 0)
            {
                level_score_ += points;
                gains_.push_back(PointsGain{points, 0.0});
            }
            finished = finished || Rules::finished(event);
        }
        if (finished)
        {
            score_ += level_score_;
            phase_ = level_index_ + 1 < campaign_.levels.size() ? RunPhase::LevelComplete
                                                                : RunPhase::CampaignComplete;
            return events;
        }
        if (world_.failed())
        {
            phase_ = RunPhase::LevelFailed;
            failed_for_ = 0.0;
        }
        return events;
    }

    // From LevelComplete: the next level.
    void next_level()
    {
        if (phase_ != RunPhase::LevelComplete || level_index_ + 1 >= campaign_.levels.size())
        {
            return;
        }
        ++level_index_;
        world_ = World{loader_(campaign_.levels[level_index_]), tunables_};
        phase_ = RunPhase::Playing;
        level_score_ = 0;
    }

    // Any level at once (dev build, --level): the total and the attempt stay. Throws
    // std::out_of_range.
    void go_to_level(std::size_t index)
    {
        if (index >= campaign_.levels.size())
        {
            throw std::out_of_range("no level " + std::to_string(index + 1) + ", there are " +
                                    std::to_string(campaign_.levels.size()));
        }
        level_index_ = index;
        world_ = World{loader_(campaign_.levels[level_index_]), tunables_};
        phase_ = RunPhase::Playing;
        failed_for_ = 0.0;
        level_score_ = 0;
    }

    // New numbers from the game config, used right away and after every restart.
    void set_tunables(const Tunables& tunables)
    {
        tunables_ = tunables;
        world_.set_tunables(tunables_);
    }

private:
    static LevelData first_level(const Campaign& campaign, const LevelLoader& loader)
    {
        if (campaign.levels.empty())
        {
            throw std::invalid_argument("campaign has no levels");
        }
        return loader(campaign.levels.front());
    }

    void restart_level()
    {
        world_ = World{world_.level(), tunables_};
        phase_ = RunPhase::Playing;
        level_score_ = 0;
    }

    void age_gains(double dt)
    {
        for (PointsGain& gain : gains_)
        {
            gain.age += dt;
        }
        std::erase_if(gains_, [](const PointsGain& gain) { return gain.age >= points_gain_time; });
    }

    Campaign campaign_;
    LevelLoader loader_;
    std::size_t level_index_ = 0;
    Tunables tunables_;
    World world_;
    RunPhase phase_ = RunPhase::Playing;
    double failed_for_ = 0.0;
    int score_ = 0;
    int level_score_ = 0;
    std::vector<PointsGain> gains_;
    int attempt_count_;
    int attempt_ = 1;
    int record_;
};

} // namespace ce::core
