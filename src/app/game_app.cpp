#include "app/game_app.hpp"

#include "app/dev_tools.hpp"
#include "app/minigames.hpp"
#include "app/player_files.hpp"
#include "core/settings/user_files.hpp"
#include "core/text/lang.hpp"
#include "input/gamepad.hpp"
#include "input/keyboard.hpp"
#include "input/menu.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <random>
#include <string_view>
#include <utility>
#include <vector>

namespace ce::app
{

using core::Screen;

namespace
{

// How long the note about a broken save file stays on the screen.
constexpr double progress_note_seconds = 8.0;
// The button that ended the run may still be pressed: the result screen does not listen at first.
constexpr double result_deaf_time = 0.6;

// How long "config reloaded" stays on the screen, seconds.
constexpr double reloaded_note_time = 2.0;

bool any_down(const core::ButtonsDown& down)
{
    for (const bool button : down)
    {
        if (button)
        {
            return true;
        }
    }
    return false;
}

// The run is over: its points ask for a name when they get into the records table. The dev
// build jumps between levels, so its points are not a record.
std::optional<PendingRecord> record_to_write(const core::Records& records,
                                             const core::Minigame& game)
{
    const int points = game.points(0);
    if (dev_tools() || !records.qualifies(game.info().id, points))
    {
        return std::nullopt;
    }
    PendingRecord pending;
    pending.id = game.info().id;
    pending.points = points;
    pending.place = records.place(pending.id, points);
    return pending;
}

// One frame of writing the name; true when it is written.
bool write_name(PendingRecord& pending, const core::MenuInput& input, bool anything_down,
                sound::Sounds& sounds)
{
    const input::Typing typing = input::read_typing();
    if (pending.wait_for_release)
    {
        pending.wait_for_release = anything_down;
        return false;
    }
    core::NameEntry& entry = pending.entry;
    const std::size_t letters = entry.letters().size();
    const std::optional<char32_t> picked = entry.picked();
    entry.input(input);
    for (const char32_t c : typing.characters)
    {
        entry.type(c);
    }
    if (typing.erase)
    {
        entry.erase();
    }
    if (typing.finish)
    {
        entry.finish();
    }
    if (entry.done())
    {
        sounds.play(sound::Cue::MenuSelect);
        return true;
    }
    if (entry.letters().size() < letters)
    {
        sounds.play(sound::Cue::MenuBack);
    }
    else if (entry.letters().size() > letters)
    {
        sounds.play(sound::Cue::MenuSelect);
    }
    else if (entry.picked() != picked)
    {
        sounds.play(sound::Cue::MenuMove);
    }
    return false;
}

// While the controls menu waits, the next key or gamepad button goes to it and nothing to
// the other menus. Returns true when the frame was used up like that.
bool wait_for_binding(core::ControlsMenu& menu, sound::Sounds& sounds)
{
    const std::optional<int> key = input::pressed_key();
    if (!menu.waiting())
    {
        return false;
    }
    const std::optional<core::PadButton> pad = input::pressed_pad_button();
    if (key)
    {
        menu.assign_key(*key);
    }
    else if (pad)
    {
        menu.assign_pad(*pad);
    }
    else if (input::leave_pressed())
    {
        menu.cancel();
    }
    if (!menu.waiting())
    {
        sounds.play(sound::Cue::MenuSelect);
    }
    return true;
}

void play_menu_sound(sound::Sounds& sounds, const core::MenuInput& input, bool screen_changed,
                     bool cursor_moved)
{
    if (screen_changed)
    {
        sounds.play(input.back ? sound::Cue::MenuBack : sound::Cue::MenuSelect);
    }
    else if (cursor_moved)
    {
        sounds.play(sound::Cue::MenuMove);
    }
}

} // namespace

GameApp::GameApp(const std::filesystem::path& assets, core::ConfigWatcher& config,
                 std::string levelled, int start_level)
    : assets_(assets)
    , config_(config)
    , levelled_(std::move(levelled))
    , start_level_(start_level)
    , sounds_(assets)
    , screen_art_(assets)
    , cast_(load_game_cast(assets))
    , flow_(minigame_infos())
    , saved_controls_(load_saved_controls(config.config().pad_layout))
    , records_(load_saved_records())
    , progress_(load_saved_progress(progress_note_))
    , progress_note_time_(progress_note_.empty() ? 0.0 : progress_note_seconds)
    , since_reload_(reloaded_note_time)
{
    if (const std::filesystem::path dir = core::user_config_dir(); !dir.empty())
    {
        input::load_gamepad_maps(dir / "gamepads.txt");
    }
    // TODO(CEL-00086): the story opens the mini-games; until then every one is open.
    for (const core::MinigameInfo& info : minigame_infos())
    {
        progress_.unlock(info.id);
    }
}

void GameApp::run()
{
    while (!WindowShouldClose() && flow_.screen() != Screen::Quit)
    {
        frame(GetFrameTime());
    }
}

void GameApp::frame(double seconds)
{
    frames_.add(seconds);
    poll_config(seconds);
    watch_gamepads(seconds);
    const Pressed pressed = read_input();

    if (flow_.screen() == Screen::Minigame)
    {
        play_minigame(pressed.down, seconds);
    }
    else if (flow_.screen() == Screen::NameEntry && pending_record_)
    {
        enter_name(pressed);
    }
    else if (flow_.screen() == Screen::Controls && controls_menu_)
    {
        change_controls(pressed.menu);
    }
    else if (flow_.screen() == Screen::Result && result_time_ < result_deaf_time)
    {
        result_time_ += seconds;
    }
    else
    {
        use_menus(pressed.menu, seconds);
    }

    sounds_.play_music(running_ ? running_->music() : "title", seconds);

    if (flow_.screen() == Screen::Controls && !controls_menu_)
    {
        controls_menu_.emplace(pressed.controls, config_.config().pad_layout);
        controls_menu_->set_gamepad(gamepads_.connected());
    }
    draw(pressed.controls, seconds);
}

void GameApp::poll_config(double seconds)
{
    since_reload_ += seconds;
    if (config_.poll(seconds))
    {
        if (running_)
        {
            running_->game().apply_config(config_.config().document);
        }
        since_reload_ = 0.0;
    }
}

// Follows the gamepads; prints them to the console when they change, unknown ones with the
// GUID for a button map in gamepads.txt.
void GameApp::watch_gamepads(double seconds)
{
    const std::vector<core::PadInfo> before = gamepads_.pads();
    gamepads_.update(input::connected_gamepads(), seconds);
    if (!gamepads_logged_ || gamepads_.pads() != before)
    {
        gamepads_logged_ = true;
        std::cout << "circus_elephant: gamepads: " << input::gamepad_report() << std::endl;
    }
    if (gamepads_.take_arrived())
    {
        hint_gamepad_ = true;
    }
}

GameApp::Pressed GameApp::read_input()
{
    Pressed pressed;
    pressed.controls =
        saved_controls_.value_or(core::default_controls(config_.config().pad_layout));
    pressed.down = input::read_keyboard(pressed.controls);
    core::ButtonsDown pad_down{};
    input::read_gamepads(pressed.controls, pad_down);
    if (any_down(pad_down))
    {
        hint_gamepad_ = true;
    }
    else if (any_down(pressed.down) || !gamepads_.connected())
    {
        hint_gamepad_ = false;
    }
    for (std::size_t i = 0; i < pressed.down.size(); ++i)
    {
        pressed.down[i] = pressed.down[i] || pad_down[i];
    }
    const core::MenuButtonsDown menu_down =
        input::read_menu_buttons(config_.config().pad_layout, flow_.screen() == Screen::NameEntry);
    pressed.menu = menu_.next(menu_down);
    pressed.menu_down = std::ranges::any_of(menu_down,
                                            [](bool held)
                                            {
                                                return held;
                                            });
    return pressed;
}

std::vector<core::ButtonsDown> GameApp::players_down(const core::ButtonsDown& down)
{
    const int count = core::players_of(flow_.chosen().style);
    if (count == 1)
    {
        return {down};
    }
    deal_gamepads(static_cast<std::size_t>(count));
    std::vector<core::ButtonsDown> players;
    for (int player = 0; player < count; ++player)
    {
        players.push_back(input::read_keyboard_of(player));
        if (const std::optional<int> pad = player_pads_[static_cast<std::size_t>(player)])
        {
            input::read_one_gamepad(*pad, players.back());
        }
    }
    return players;
}

void GameApp::deal_gamepads(std::size_t players)
{
    for (const int pad : input::gamepad_numbers())
    {
        const auto end = player_pads_.begin() + static_cast<std::ptrdiff_t>(players);
        if (std::find(player_pads_.begin(), end, pad) != end)
        {
            continue;
        }
        const auto free = std::find(player_pads_.begin(), end, std::nullopt);
        if (free != end)
        {
            *free = pad;
        }
    }
}

void GameApp::play_minigame(const core::ButtonsDown& down, double seconds)
{
    if (!running_)
    {
        start_minigame();
    }
    if (input::leave_pressed())
    {
        sounds_.play(sound::Cue::MenuBack);
        end_run();
        running_.reset();
        flow_.minigame_over(pending_record_.has_value());
        return;
    }
    std::vector<core::ButtonsDown> players = players_down(down);
    for (std::size_t player = 0; player < players.size(); ++player)
    {
        wait_for_release_[player] = wait_for_release_[player] && any_down(players[player]);
        if (wait_for_release_[player])
        {
            players[player] = core::ButtonsDown{};
        }
    }
    dev_level_keys(running_->game());
    const int steps = clock_.advance(seconds);
    for (int i = 0; i < steps; ++i)
    {
        std::vector<core::InputFrame> frames;
        for (std::size_t player = 0; player < players.size(); ++player)
        {
            frames.push_back(trackers_[player].next(players[player]));
        }
        running_->game().step(frames, clock_.dt());
    }
    for (const sound::Cue cue : running_->take_cues())
    {
        sounds_.play(cue);
    }
    if (running_->game().outcome() == core::MinigameOutcome::Playing)
    {
        return;
    }
    end_run();
    result_.minigame = std::string{flow_.chosen().id};
    result_.won = running_->game().outcome() == core::MinigameOutcome::Won;
    result_.points = running_->game().points(0);
    result_.total = progress_.points;
    result_.place = pending_record_ ? std::optional{pending_record_->place} : std::nullopt;
    running_.reset();
    result_time_ = 0.0;
    flow_.minigame_finished(pending_record_.has_value());
}

void GameApp::start_minigame()
{
    const MinigameModule* module = find_minigame(flow_.chosen().id);
    core::MinigameSetup setup;
    setup.players = core::players_of(module->info->style);
    setup.seed = std::random_device{}();
    setup.record = records_.best(module->info->id);
    if (const core::RecordEntry* top = records_.top(module->info->id))
    {
        setup.record_holder = top->name;
    }
    setup.start_level = module->info->id == levelled_ ? start_level_ : 0;
    setup.guests = core::hall_guests(cast_, module->info->id, progress_);
    running_ = module->start(assets_, config_.config().document, setup);
    clock_ = core::FixedStep{};
    trackers_ = {};
    wait_for_release_.fill(true);
    player_pads_ = {};
}

void GameApp::end_run()
{
    pending_record_ = record_to_write(records_, running_->game());
    const int points = running_->game().points(0);
    // The dev build jumps between levels: its points are not kept.
    if (!dev_tools() && points > 0)
    {
        progress_.add_points(points);
        save_progress(progress_);
    }
}

void GameApp::enter_name(const Pressed& pressed)
{
    const bool anything_down = any_down(pressed.down) || pressed.menu_down;
    if (write_name(*pending_record_, pressed.menu, anything_down, sounds_))
    {
        if (const std::optional<std::size_t> place = records_.add(
                pending_record_->id, pending_record_->entry.name(), pending_record_->points))
        {
            fresh_record_.emplace(pending_record_->id, *place);
        }
        save_records(records_);
        pending_record_.reset();
        flow_.name_entered();
    }
}

void GameApp::change_controls(const core::MenuInput& input)
{
    controls_menu_->set_gamepad(gamepads_.connected());
    if (!wait_for_binding(*controls_menu_, sounds_))
    {
        const std::size_t row = controls_menu_->row();
        const core::ControlsColumn column = controls_menu_->column();
        controls_menu_->input(input);
        flow_.input(input);
        if (flow_.screen() != Screen::Controls)
        {
            sounds_.play(sound::Cue::MenuBack);
            controls_menu_.reset();
        }
        else if (input.confirm)
        {
            sounds_.play(sound::Cue::MenuSelect);
        }
        else if (row != controls_menu_->row() || column != controls_menu_->column())
        {
            sounds_.play(sound::Cue::MenuMove);
        }
    }
    if (controls_menu_ && controls_menu_->take_changed())
    {
        saved_controls_ = controls_menu_->controls();
        save_controls(*saved_controls_);
    }
}

void GameApp::use_menus(const core::MenuInput& input, double seconds)
{
    const Screen before = flow_.screen();
    const std::size_t cursor_before = flow_.cursor();
    flow_.input(input);
    const int language_step = flow_.take_language_step();
    if (language_step != 0)
    {
        step_language(assets_, language_step);
    }
    play_menu_sound(sounds_, input, before != flow_.screen() || language_step != 0,
                    cursor_before != flow_.cursor());
    if (before == Screen::HighScores && flow_.screen() != Screen::HighScores)
    {
        fresh_record_.reset();
    }
    title_time_ =
        flow_.screen() == Screen::Title && before == Screen::Title ? title_time_ + seconds : 0.0;
    credits_time_ = flow_.screen() == Screen::Credits && before == Screen::Credits
                        ? credits_time_ + seconds
                        : 0.0;
    if (flow_.screen() == Screen::Result)
    {
        result_time_ += seconds;
    }
}

void GameApp::draw(const core::Controls& controls, double seconds)
{
    BeginDrawing();
    draw_screen(controls);
    progress_note_time_ = std::max(0.0, progress_note_time_ - seconds);
    render::draw_gamepad_note(progress_note_time_ > 0.0 ? progress_note_ : gamepads_.note());
    draw_config_note();
    draw_dev_strip(running_ ? &running_->game() : nullptr, GetScreenWidth(), frames_);
    EndDrawing();
}

void GameApp::draw_screen(const core::Controls& controls)
{
    switch (flow_.screen())
    {
    case Screen::Title:
        render::draw_title(screen_art_, title_time_);
        break;
    case Screen::MainMenu:
        render::draw_main_menu(flow_, progress_.points, screen_art_);
        break;
    case Screen::Settings:
        render::draw_settings(flow_, core::tr("language.name"));
        break;
    case Screen::MinigameList:
        render::draw_minigame_list(flow_, screen_art_);
        break;
    case Screen::NameEntry:
        if (pending_record_)
        {
            render::draw_name_entry(pending_record_->entry, pending_record_->points,
                                    pending_record_->place, screen_art_, GetTime());
        }
        break;
    case Screen::HighScores:
    {
        const std::string_view id = flow_.records_minigame().id;
        std::optional<std::size_t> fresh;
        if (fresh_record_ && fresh_record_->first == id)
        {
            fresh = fresh_record_->second;
        }
        render::draw_high_scores(flow_, records_.table(id), fresh, screen_art_);
        break;
    }
    case Screen::Controls:
        render::draw_controls(*controls_menu_, config_.config().pad_layout, gamepads_.name());
        break;
    case Screen::Minigame:
        if (running_)
        {
            running_->draw(
                core::control_labels(controls, hint_gamepad_, config_.config().pad_layout),
                clock_.alpha());
        }
        break;
    case Screen::Credits:
        render::draw_credits(credits_time_);
        break;
    case Screen::Result:
        render::draw_result(result_, screen_art_, result_time_);
        break;
    case Screen::Quit:
        ClearBackground(BLACK);
        break;
    }
}

// A line at the bottom of the screen about the game config: its error, or a short note
// that new numbers are in use.
void GameApp::draw_config_note() const
{
    const int font = 20;
    const int y = GetScreenHeight() - font - 10;
    if (!config_.error().empty())
    {
        const std::string text = "config: " + config_.error();
        DrawRectangle(0, y - 6, GetScreenWidth(), font + 12, Fade(BLACK, 0.7F));
        render::draw_text(text, 10, y, font, RED);
    }
    else if (since_reload_ < reloaded_note_time)
    {
        render::draw_text("config reloaded", 10, y, font, DARKGREEN);
    }
}

} // namespace ce::app
