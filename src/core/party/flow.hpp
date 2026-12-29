#pragma once

#include "core/party/minigame.hpp"

#include <array>
#include <cstddef>
#include <span>
#include <vector>

namespace ce::core
{

// Menu buttons pressed in this frame. Arrows, the d-pad and the left stick move; A chooses,
// B goes back (like on a Nintendo controller).
struct MenuInput
{
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
    bool confirm = false;
    bool back = false;
};

// Which menu buttons are down right now; MenuTracker turns it into MenuInput.
enum class MenuButton
{
    Up,
    Down,
    Left,
    Right,
    Confirm,
    Back,
};

inline constexpr std::size_t menu_button_count = 6;
using MenuButtonsDown = std::array<bool, menu_button_count>;

class MenuTracker
{
public:
    MenuInput next(const MenuButtonsDown& down);

private:
    MenuButtonsDown previous_{};
};

// The screens around the mini-games (SPEC.md, "Рамка игры").
enum class Screen
{
    Title,
    MainMenu,
    MinigameList,
    Minigame,
    // "Settings": the controls and the language.
    Settings,
    // "Settings" -> "Controls": which keys and gamepad buttons the game buttons are
    // (ControlsMenu).
    Controls,
    // The run is over (CEL-00037): made it or not, the points; again, the list or the name.
    Result,
    // A new record: the player writes a name (NameEntry).
    NameEntry,
    // "Records": the best results of a mini-game with their names.
    HighScores,
    // Who made the game (game_credits()).
    Credits,
    Quit,
};

// TODO(CEL-00086): "Story" comes with its own step.
enum class MainMenuItem
{
    Minigames,
    Records,
    Settings,
    Credits,
    Quit,
};

inline constexpr std::array<MainMenuItem, 5> main_menu_items = {
    MainMenuItem::Minigames, MainMenuItem::Records, MainMenuItem::Settings, MainMenuItem::Credits,
    MainMenuItem::Quit};

enum class SettingsItem
{
    Controls,
    Language,
};

inline constexpr std::array<SettingsItem, 2> settings_items = {SettingsItem::Controls,
                                                               SettingsItem::Language};

// Moves between the screens: title -> main menu -> mini-game list -> mini-game -> back to
// the list; main menu -> records, settings or credits and back; settings -> controls and back.
// Knows nothing about drawing or keys. On the controls screen only "back" is handled here, the
// rest goes to ControlsMenu.
class PartyFlow
{
public:
    // The mini-games open for play, in menu order.
    explicit PartyFlow(std::vector<MinigameInfo> minigames);

    Screen screen() const;
    // The highlighted item of the main menu, the settings or the mini-game list.
    std::size_t cursor() const;
    std::span<const MinigameInfo> minigames() const;
    // The mini-game being played (valid on Screen::Minigame).
    const MinigameInfo& chosen() const;
    // Whose records the records screen shows; left/right there go to the next mini-game.
    const MinigameInfo& records_minigame() const;

    void input(const MenuInput& input);
    // The player left the mini-game: back to the list, or first to the name when the points
    // got into the records table.
    void minigame_over(bool new_record = false);
    // The mini-game is played to the end: the result screen. There A plays it again, B goes to
    // the list; after a new record both go to the name first.
    void minigame_finished(bool new_record = false);
    // The name of the new record is written: its records, then back to the list.
    void name_entered();
    // How many languages to step on the settings screen since the last call: +1 for A or right
    // on "Language", -1 for left; 0 when there was nothing. The caller switches the language.
    int take_language_step();

private:
    std::size_t item_count() const;
    // To the next mini-game with points, `step` of them to the right.
    void turn_records(std::size_t step);

    std::vector<MinigameInfo> minigames_;
    Screen screen_ = Screen::Title;
    std::size_t main_cursor_ = 0;
    std::size_t list_cursor_ = 0;
    std::size_t settings_cursor_ = 0;
    int language_step_ = 0;
    std::size_t records_cursor_ = 0;
    bool result_new_record_ = false;
    // Where the records screen goes back to: the main menu or, after a new record, the list.
    Screen records_back_ = Screen::MainMenu;
};

} // namespace ce::core
