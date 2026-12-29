#pragma once

#include "core/input/controls.hpp"
#include "core/input/controls_menu.hpp"
#include "core/input/gamepad_watch.hpp"
#include "core/input/input_frame.hpp"
#include "core/party/cast.hpp"
#include "core/party/flow.hpp"
#include "core/party/name_entry.hpp"
#include "core/party/progress.hpp"
#include "core/party/records.hpp"
#include "core/settings/config.hpp"
#include "core/time/fixed_step.hpp"
#include "core/time/frame_stats.hpp"
#include "render/minigame_play.hpp"
#include "render/screens/screens.hpp"
#include "sound/sounds.hpp"

#include <array>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace ce::app
{

// The run's points that wait for the player's name before they go into the records table.
struct PendingRecord
{
    std::string id;
    int points = 0;
    std::size_t place = 0;
    core::NameEntry entry;
    // The button that ended the run may still be held: no typing until everything is let go.
    bool wait_for_release = true;
};

// The whole game: title, menus and the chosen mini-game. The window is open while it lives.
class GameApp
{
public:
    // `start_level` - the level the mini-game `levelled` begins with, 0 is the first; the
    // others begin with their first.
    GameApp(const std::filesystem::path& assets, core::ConfigWatcher& config, std::string levelled,
            int start_level);

    // Until "Quit" or the window closes.
    void run();

private:
    // What the players press in this frame.
    struct Pressed
    {
        core::Controls controls;
        core::ButtonsDown down{};
        core::MenuInput menu;
        bool menu_down = false; // any menu button
    };

    void frame(double seconds);
    void poll_config(double seconds);
    void watch_gamepads(double seconds);
    Pressed read_input();

    // The buttons of everybody who plays: one player has all the controls, two share them.
    std::vector<core::ButtonsDown> players_down(const core::ButtonsDown& down);
    // Whoever has no gamepad yet gets the next free one and keeps it until the run is over.
    void deal_gamepads(std::size_t players);

    // One frame of a screen.
    void play_minigame(const core::ButtonsDown& down, double seconds);
    void enter_name(const Pressed& pressed);
    void change_controls(const core::MenuInput& input);
    void use_menus(const core::MenuInput& input, double seconds);

    void start_minigame();
    // The run is over: its points are kept, those of a record wait for a name.
    void end_run();

    void draw(const core::Controls& controls, double seconds);
    void draw_screen(const core::Controls& controls);
    void draw_config_note() const;

    std::filesystem::path assets_;
    core::ConfigWatcher& config_;
    std::string levelled_;
    int start_level_;
    sound::Sounds sounds_;
    render::ScreenArt screen_art_;
    core::Cast cast_;

    core::PartyFlow flow_;
    core::MenuTracker menu_;
    core::GamepadWatch gamepads_;
    bool gamepads_logged_ = false;
    // The hints show gamepad buttons after a gamepad button or when a gamepad comes, keys
    // after a key.
    bool hint_gamepad_ = false;
    std::optional<core::Controls> saved_controls_;
    std::optional<core::ControlsMenu> controls_menu_;

    std::unique_ptr<render::MinigamePlay> running_;
    core::FixedStep clock_;
    std::array<core::InputTracker, core::max_players> trackers_;
    // The A that chose the mini-game is still held when it starts: the game gets its
    // buttons of a player only after he has let everything go.
    std::array<bool, core::max_players> wait_for_release_{};
    std::array<std::optional<int>, core::max_players> player_pads_{};

    core::Records records_;
    std::string progress_note_;
    core::Progress progress_;
    std::optional<PendingRecord> pending_record_;
    // The result just written: highlighted on the records screen.
    std::optional<std::pair<std::string, std::size_t>> fresh_record_;
    render::RunResult result_;

    // Seconds.
    double title_time_ = 0.0;
    double credits_time_ = 0.0;
    double result_time_ = 0.0;
    double progress_note_time_ = 0.0;
    double since_reload_;
    core::FrameMeter frames_;
};

} // namespace ce::app
