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

// A mini-game run from the first level to the last, shared by the mini-games with levels
// (owner, 2026-11-27, 2026-11-28, 2026-12-02): points always add up, over the levels and
// over the falls; a fall takes an attempt and the same level starts over; the podium leads
// to the next level; no attempts left or the last level done - the points are the result.
//
// Rules gives the mini-game:
//   types World, LevelData, Tunables, Event;
//   static LevelData load_level(const std::filesystem::path&);
//   static int points(const Event&, const Tunables&);  - points the event brings
//   static bool finished(const Event&);                - the level is done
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

    // Points of this run so far.
    int score() const
    {
        return score_;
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
    // The result of this run: the points never burn, so it is the score.
    int best() const
    {
        return score_;
    }
    // The best points ever: the records file or this run, whichever is more.
    int record() const
    {
        return std::max(record_, score_);
    }

    std::vector<Event> step(const InputFrame& input, double dt)
    {
        const bool a = input.pressed(GameButton::A);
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
                if (attempts_left() > 0)
                {
                    ++attempt_;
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
        for (const Event& event : events)
        {
            score_ += Rules::points(event, tunables_);
            if (Rules::finished(event))
            {
                phase_ = level_index_ + 1 < campaign_.levels.size() ? RunPhase::LevelComplete
                                                                    : RunPhase::CampaignComplete;
            }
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
    }

    // Any level at once (dev build, --level): the points and the attempt stay. Throws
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
    }

    Campaign campaign_;
    LevelLoader loader_;
    std::size_t level_index_ = 0;
    Tunables tunables_;
    World world_;
    RunPhase phase_ = RunPhase::Playing;
    double failed_for_ = 0.0;
    int score_ = 0;
    int attempt_count_;
    int attempt_ = 1;
    int record_;
};

} // namespace ce::core
