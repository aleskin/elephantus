#include "app/dev_tools.hpp"
#include "app/minigames.hpp"
#include "app/screen_shots.hpp"
#include "app/script_run.hpp"
#include "core/game_info.hpp"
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
#include "core/settings/user_files.hpp"
#include "core/text/kv_file.hpp"
#include "core/text/lang.hpp"
#include "core/time/fixed_step.hpp"
#include "core/time/frame_stats.hpp"
#include "input/gamepad.hpp"
#include "input/keyboard.hpp"
#include "input/menu.hpp"
#include "render/screens/screens.hpp"
#include "render/text.hpp"
#include "sound/sounds.hpp"

#include <raylib.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{

namespace fs = std::filesystem;

constexpr int window_width = 1280;
constexpr int window_height = 720;
// How long the note about a broken save file stays on the screen.
constexpr double progress_note_seconds = 8.0;
// The button that ended the run may still be pressed: the result screen does not listen at first.
constexpr double result_deaf_time = 0.6;

// circus_elephant [--assets DIR] [--lang CODE] [--level N]
//                 [--minigame ID --script FILE [--shots DIR]]
//                 [--minigame ID --perf FILE [--perf-budget MS]] [--screens DIR]
// Without --script, --perf or --screens: the title, the menus and the mini-games.
struct Options
{
    std::optional<fs::path> assets;
    // The language of the texts, assets/lang/<CODE>.txt; otherwise the one chosen in the
    // settings, otherwise the computer's. Scripts and shots are Russian unless told.
    std::optional<std::string> lang;
    // The mini-game a script plays.
    std::string minigame = "circus";
    std::optional<fs::path> script;
    fs::path shots = "build/shots";
    // Saves a PNG of every menu screen into DIR and exits.
    std::optional<fs::path> screens;
    // The level a mini-game begins with, 1 is the first.
    int level = 1;
    // Plays this script drawing every frame and reports how long the frames take.
    std::optional<fs::path> perf;
    // The slowest frame time, milliseconds, that 95 of 100 frames may take in --perf.
    double perf_budget = 10.0;
};

Options parse_options(int argc, char** argv)
{
    Options options;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view name{argv[i]};
        if (i + 1 >= argc)
        {
            throw std::invalid_argument("missing value after " + std::string{name});
        }
        const fs::path value{argv[++i]};
        if (name == "--assets")
        {
            options.assets = value;
        }
        else if (name == "--lang")
        {
            options.lang = value.string();
        }
        else if (name == "--minigame")
        {
            options.minigame = value.string();
        }
        else if (name == "--script")
        {
            options.script = value;
        }
        else if (name == "--shots")
        {
            options.shots = value;
        }
        else if (name == "--level")
        {
            options.level = std::stoi(value.string());
            if (options.level < 1)
            {
                throw std::invalid_argument("--level starts at 1");
            }
        }
        else if (name == "--perf")
        {
            options.perf = value;
        }
        else if (name == "--perf-budget")
        {
            options.perf_budget = std::stod(value.string());
        }
        else if (name == "--screens")
        {
            options.screens = value;
        }
        else
        {
            throw std::invalid_argument("unknown option " + std::string{name});
        }
    }
    return options;
}

// --assets DIR, otherwise ./assets, otherwise assets next to the game (release archive),
// otherwise assets next to the build folder.
fs::path find_assets(const Options& options)
{
    if (options.assets)
    {
        return *options.assets;
    }
    if (fs::is_directory("assets"))
    {
        return "assets";
    }
    const fs::path exe_dir{GetApplicationDirectory()};
    if (fs::is_directory(exe_dir / "assets"))
    {
        return exe_dir / "assets";
    }
    return exe_dir / ".." / "assets";
}

// How long "config reloaded" stays on the screen, seconds.
constexpr double reloaded_note_time = 2.0;

// A line at the bottom of the screen about the game config: its error, or a short note
// that new numbers are in use.
void draw_config_note(const ce::core::ConfigWatcher& config, double since_reload)
{
    const int font = 20;
    const int y = window_height - font - 10;
    if (!config.error().empty())
    {
        const std::string text = "config: " + config.error();
        DrawRectangle(0, y - 6, window_width, font + 12, Fade(BLACK, 0.7F));
        ce::render::draw_text(text, 10, y, font, RED);
    }
    else if (since_reload < reloaded_note_time)
    {
        ce::render::draw_text("config reloaded", 10, y, font, DARKGREEN);
    }
}

// Follows the gamepads; prints them to the console when they change, unknown ones with the
// GUID for a button map in gamepads.txt.
void watch_gamepads(ce::core::GamepadWatch& watch, double frame, bool& logged)
{
    const std::vector<ce::core::PadInfo> before = watch.pads();
    watch.update(ce::input::connected_gamepads(), frame);
    if (!logged || watch.pads() != before)
    {
        logged = true;
        std::cout << "circus_elephant: gamepads: " << ce::input::gamepad_report() << std::endl;
    }
}

bool any_down(const ce::core::ButtonsDown& down)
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

// The controls the player saved in "Settings" -> "Controls"; nullopt means the defaults.
// A broken file is reported and the defaults are used, the file stays as it is.
std::optional<ce::core::Controls> load_saved_controls(ce::core::PadLayout layout)
{
    const fs::path dir = ce::core::user_config_dir();
    if (dir.empty())
    {
        return std::nullopt;
    }
    try
    {
        return ce::core::load_controls(dir / "controls.txt", layout);
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: controls: " << error.what() << "; using the defaults\n";
        return std::nullopt;
    }
}

// Keeps the controls changed in "Settings" -> "Controls" for the next runs.
void save_controls(const ce::core::Controls& controls)
{
    const fs::path dir = ce::core::user_config_dir();
    if (dir.empty())
    {
        return;
    }
    try
    {
        ce::core::write_text_file(dir / "controls.txt", ce::core::format_controls(controls));
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: controls: " << error.what() << "\n";
    }
}

// The language chosen in "Settings" -> "Language"; empty when none was chosen.
std::string saved_language()
{
    const fs::path dir = ce::core::user_config_dir();
    if (dir.empty() || !fs::exists(dir / "settings.txt"))
    {
        return {};
    }
    try
    {
        const ce::core::KvDocument document = ce::core::load_kv_file(dir / "settings.txt");
        const ce::core::KvSection* game = document.first("game");
        return game == nullptr ? std::string{} : game->text("language", "");
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: settings: " << error.what() << "\n";
        return {};
    }
}

void save_language(const std::string& code)
{
    const fs::path dir = ce::core::user_config_dir();
    if (dir.empty())
    {
        return;
    }
    try
    {
        ce::core::write_text_file(dir / "settings.txt",
                                  "# Elephantus: what was chosen in \"Settings\".\n\n"
                                  "[game]\nlanguage = " +
                                      code + "\n");
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: settings: " << error.what() << "\n";
    }
}

// The texts of assets/lang/<code>.txt over English; English alone when that file is missing
// or broken.
void set_language(const fs::path& assets, const std::string& code)
{
    const fs::path dir = assets / "lang";
    const ce::core::Language english = ce::core::load_language(dir, ce::core::base_language);
    if (code != ce::core::base_language)
    {
        try
        {
            ce::core::use_language(ce::core::load_language(dir, code), english);
            return;
        }
        catch (const std::exception& error)
        {
            std::cerr << "circus_elephant: language: " << error.what() << "; using English\n";
        }
    }
    ce::core::use_language(english, english);
}

// "Settings" -> "Language": `step` languages on, round the list of assets/lang.
void step_language(const fs::path& assets, int step)
{
    const std::vector<ce::core::LanguageInfo> languages =
        ce::core::list_languages(assets / "lang");
    if (languages.empty())
    {
        return;
    }
    const auto count = static_cast<int>(languages.size());
    int index = 0;
    for (int i = 0; i < count; ++i)
    {
        if (languages[static_cast<std::size_t>(i)].code == ce::core::language_code())
        {
            index = i;
        }
    }
    index = ((index + step) % count + count) % count;
    const std::string& code = languages[static_cast<std::size_t>(index)].code;
    set_language(assets, code);
    save_language(code);
}

std::optional<fs::path> records_path()
{
    const fs::path dir = ce::core::user_data_dir();
    if (dir.empty())
    {
        return std::nullopt;
    }
    return dir / "records.txt";
}

// A broken records file is put aside as records.txt.broken.
ce::core::Records load_saved_records()
{
    const std::optional<fs::path> path = records_path();
    if (!path)
    {
        return {};
    }
    try
    {
        return ce::core::load_records(*path);
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: records: " << error.what() << "; starting with none\n";
        ce::core::put_aside(*path);
        return {};
    }
}

// The best points of every mini-game, for the next runs.
void save_records(const ce::core::Records& records)
{
    const std::optional<fs::path> path = records_path();
    if (!path)
    {
        return;
    }
    try
    {
        ce::core::write_text_file(*path, ce::core::format_records(records));
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: records: " << error.what() << "\n";
    }
}

std::optional<fs::path> progress_path()
{
    const fs::path dir = ce::core::user_data_dir();
    if (dir.empty())
    {
        return std::nullopt;
    }
    return dir / "save.txt";
}

// A broken save file is put aside as save.txt.broken, the game starts over and says so in
// `note`.
ce::core::Progress load_saved_progress(std::string& note)
{
    const std::optional<fs::path> path = progress_path();
    if (!path)
    {
        return {};
    }
    try
    {
        return ce::core::load_progress(*path);
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: save: " << error.what() << "; starting over\n";
        ce::core::put_aside(*path);
        note = ce::core::tr("progress.broken");
        return {};
    }
}

void save_progress(const ce::core::Progress& progress)
{
    const std::optional<fs::path> path = progress_path();
    if (!path)
    {
        return;
    }
    try
    {
        ce::core::write_text_file(*path, ce::core::format_progress(progress));
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: save: " << error.what() << "\n";
    }
}

// The run is over: its points go to the players' points. Not in the dev build, which jumps
// between levels.
void keep_points(ce::core::Progress& progress, const ce::core::Minigame& game)
{
    const int points = game.points(0);
    if (ce::app::dev_tools() || points <= 0)
    {
        return;
    }
    progress.add_points(points);
    save_progress(progress);
}

// Everybody of the game (CEL-00109); a broken file is told and the hall has no guests.
ce::core::Cast load_game_cast(const fs::path& assets)
{
    try
    {
        return ce::core::load_cast(assets / "cast.txt");
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: cast: " << error.what() << "\n";
        return {};
    }
}

// Every mini-game open: for the scripts and the shots.
ce::core::Progress all_open()
{
    ce::core::Progress progress;
    for (const ce::core::MinigameInfo& info : ce::app::minigame_infos())
    {
        progress.unlock(info.id);
    }
    return progress;
}

// The run's points that wait for the player's name before they go into the records table.
struct PendingRecord
{
    std::string id;
    int points = 0;
    std::size_t place = 0;
    ce::core::NameEntry entry;
    // The button that ended the run may still be held: no typing until everything is let go.
    bool wait_for_release = true;
};

// The run is over: its points ask for a name when they get into the records table. The dev
// build jumps between levels, so its points are not a record.
std::optional<PendingRecord> record_to_write(const ce::core::Records& records,
                                             const ce::core::Minigame& game)
{
    const int points = game.points(0);
    if (ce::app::dev_tools() || !records.qualifies(game.info().id, points))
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
bool write_name(PendingRecord& pending, const ce::core::MenuInput& input, bool anything_down,
                ce::sound::Sounds& sounds)
{
    const ce::input::Typing typing = ce::input::read_typing();
    if (pending.wait_for_release)
    {
        pending.wait_for_release = anything_down;
        return false;
    }
    ce::core::NameEntry& entry = pending.entry;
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
        sounds.play(ce::sound::Cue::MenuSelect);
        return true;
    }
    if (entry.letters().size() < letters)
    {
        sounds.play(ce::sound::Cue::MenuBack);
    }
    else if (entry.letters().size() > letters)
    {
        sounds.play(ce::sound::Cue::MenuSelect);
    }
    else if (entry.picked() != picked)
    {
        sounds.play(ce::sound::Cue::MenuMove);
    }
    return false;
}

// While the controls menu waits, the next key or gamepad button goes to it and nothing to
// the other menus. Returns true when the frame was used up like that.
bool wait_for_binding(ce::core::ControlsMenu& menu, ce::sound::Sounds& sounds)
{
    const std::optional<int> key = ce::input::pressed_key();
    if (!menu.waiting())
    {
        return false;
    }
    const std::optional<ce::core::PadButton> pad = ce::input::pressed_pad_button();
    if (key)
    {
        menu.assign_key(*key);
    }
    else if (pad)
    {
        menu.assign_pad(*pad);
    }
    else if (ce::input::leave_pressed())
    {
        menu.cancel();
    }
    if (!menu.waiting())
    {
        sounds.play(ce::sound::Cue::MenuSelect);
    }
    return true;
}

void play_menu_sound(ce::sound::Sounds& sounds, const ce::core::MenuInput& input,
                     bool screen_changed, bool cursor_moved)
{
    if (screen_changed)
    {
        sounds.play(input.back ? ce::sound::Cue::MenuBack : ce::sound::Cue::MenuSelect);
    }
    else if (cursor_moved)
    {
        sounds.play(ce::sound::Cue::MenuMove);
    }
}

// Prints the frame times of a --perf run; false when they are over the budget.
bool report_perf(const fs::path& script, const ce::core::FrameStats& stats, double budget_ms)
{
    const double p95 = stats.percentile(0.95) * 1000.0;
    const bool ok = p95 <= budget_ms;
    std::cout << std::fixed << std::setprecision(2) << "perf: " << script.stem().string()
              << ": frames " << stats.count() << ", mean " << stats.mean() * 1000.0 << " ms, 95% "
              << p95 << " ms, worst " << stats.worst() * 1000.0 << " ms"
              << (ok ? "" : "  OVER BUDGET") << " (budget " << budget_ms << " ms)" << std::endl;
    return ok;
}

// The whole game: title, menus and the chosen mini-game, until "Quit" or the window closes.
void play(const fs::path& assets, ce::core::ConfigWatcher& config, int start_level)
{
    using ce::core::Screen;
    ce::sound::Sounds sounds{assets};
    ce::core::PartyFlow flow{ce::app::minigame_infos()};
    ce::core::MenuTracker menu;
    std::unique_ptr<ce::render::MinigamePlay> running;
    ce::core::FixedStep clock;
    ce::core::InputTracker tracker;
    // The A that chose the mini-game is still held when it starts: the game gets its
    // buttons only after everything is let go.
    bool wait_for_release = false;
    double title_time = 0.0;
    ce::render::ScreenArt screen_art{assets};
    double credits_time = 0.0;
    ce::render::RunResult result;
    double result_time = 0.0;
    double since_reload = reloaded_note_time;
    ce::core::GamepadWatch gamepads;
    bool gamepads_logged = false;
    if (const fs::path dir = ce::core::user_config_dir(); !dir.empty())
    {
        ce::input::load_gamepad_maps(dir / "gamepads.txt");
    }
    std::optional<ce::core::Controls> saved_controls =
        load_saved_controls(config.config().pad_layout);
    std::optional<ce::core::ControlsMenu> controls_menu;
    ce::core::Records records = load_saved_records();
    std::string progress_note;
    ce::core::Progress progress = load_saved_progress(progress_note);
    const ce::core::Cast cast = load_game_cast(assets);
    double progress_note_time = progress_note.empty() ? 0.0 : progress_note_seconds;
    // TODO(CEL-00086): the story opens the mini-games; until then every one is open.
    for (const ce::core::MinigameInfo& info : ce::app::minigame_infos())
    {
        progress.unlock(info.id);
    }
    std::optional<PendingRecord> pending_record;
    // The result just written: highlighted on the records screen.
    std::optional<std::pair<std::string, std::size_t>> fresh_record;
    // The hints show gamepad buttons after a gamepad button or when a gamepad comes, keys
    // after a key.
    bool hint_gamepad = false;
    ce::core::FrameMeter frames;
    while (!WindowShouldClose() && flow.screen() != Screen::Quit)
    {
        const double frame = GetFrameTime();
        since_reload += frame;
        frames.add(frame);
        if (config.poll(frame))
        {
            if (running)
            {
                running->game().apply_config(config.config().document);
            }
            since_reload = 0.0;
        }
        watch_gamepads(gamepads, frame, gamepads_logged);
        if (gamepads.take_arrived())
        {
            hint_gamepad = true;
        }

        const ce::core::Controls controls =
            saved_controls.value_or(ce::core::default_controls(config.config().pad_layout));
        ce::core::ButtonsDown down = ce::input::read_keyboard(controls);
        ce::core::ButtonsDown pad_down{};
        ce::input::read_gamepads(controls, pad_down);
        if (any_down(pad_down))
        {
            hint_gamepad = true;
        }
        else if (any_down(down) || !gamepads.connected())
        {
            hint_gamepad = false;
        }
        for (std::size_t i = 0; i < down.size(); ++i)
        {
            down[i] = down[i] || pad_down[i];
        }
        const ce::core::MenuButtonsDown menu_down = ce::input::read_menu_buttons(
            config.config().pad_layout, flow.screen() == Screen::NameEntry);
        const ce::core::MenuInput menu_input = menu.next(menu_down);

        if (flow.screen() == Screen::Minigame)
        {
            if (!running)
            {
                const ce::app::MinigameModule* module = ce::app::find_minigame(flow.chosen().id);
                // TODO(CEL-00046): one player until players can join with their own controllers.
                ce::core::MinigameSetup setup;
                setup.record = records.best(module->info->id);
                if (const ce::core::RecordEntry* top = records.top(module->info->id))
                {
                    setup.record_holder = top->name;
                }
                setup.start_level = start_level;
                setup.guests = ce::core::hall_guests(cast, module->info->id, progress);
                running = module->start(assets, config.config().document, setup);
                clock = ce::core::FixedStep{};
                tracker = ce::core::InputTracker{};
                wait_for_release = true;
            }
            if (ce::input::leave_pressed())
            {
                sounds.play(ce::sound::Cue::MenuBack);
                pending_record = record_to_write(records, running->game());
                keep_points(progress, running->game());
                running.reset();
                flow.minigame_over(pending_record.has_value());
            }
            else
            {
                if (wait_for_release && !any_down(down))
                {
                    wait_for_release = false;
                }
                const ce::core::ButtonsDown game_down =
                    wait_for_release ? ce::core::ButtonsDown{} : down;
                ce::app::dev_level_keys(running->game());
                const int steps = clock.advance(frame);
                for (int i = 0; i < steps; ++i)
                {
                    const ce::core::InputFrame input = tracker.next(game_down);
                    running->game().step({&input, 1}, clock.dt());
                }
                for (const ce::sound::Cue cue : running->take_cues())
                {
                    sounds.play(cue);
                }
                if (running->game().outcome() != ce::core::MinigameOutcome::Playing)
                {
                    pending_record = record_to_write(records, running->game());
                    keep_points(progress, running->game());
                    result.minigame = std::string{flow.chosen().id};
                    result.won =
                        running->game().outcome() == ce::core::MinigameOutcome::Won;
                    result.points = running->game().points(0);
                    result.total = progress.points;
                    result.write_name = pending_record.has_value();
                    result.new_record = pending_record && pending_record->place == 0;
                    running.reset();
                    result_time = 0.0;
                    flow.minigame_finished(pending_record.has_value());
                }
            }
        }
        else if (flow.screen() == Screen::NameEntry && pending_record)
        {
            const bool anything_down = any_down(down) || std::ranges::any_of(menu_down,
                                                                             [](bool held)
                                                                             {
                                                                                 return held;
                                                                             });
            if (write_name(*pending_record, menu_input, anything_down, sounds))
            {
                if (const std::optional<std::size_t> place = records.add(
                        pending_record->id, pending_record->entry.name(), pending_record->points))
                {
                    fresh_record.emplace(pending_record->id, *place);
                }
                save_records(records);
                pending_record.reset();
                flow.name_entered();
            }
        }
        else if (flow.screen() == Screen::Controls && controls_menu)
        {
            controls_menu->set_gamepad(gamepads.connected());
            if (!wait_for_binding(*controls_menu, sounds))
            {
                const std::size_t row = controls_menu->row();
                const ce::core::ControlsColumn column = controls_menu->column();
                controls_menu->input(menu_input);
                flow.input(menu_input);
                if (flow.screen() != Screen::Controls)
                {
                    sounds.play(ce::sound::Cue::MenuBack);
                    controls_menu.reset();
                }
                else if (menu_input.confirm)
                {
                    sounds.play(ce::sound::Cue::MenuSelect);
                }
                else if (row != controls_menu->row() || column != controls_menu->column())
                {
                    sounds.play(ce::sound::Cue::MenuMove);
                }
            }
            if (controls_menu && controls_menu->take_changed())
            {
                saved_controls = controls_menu->controls();
                save_controls(*saved_controls);
            }
        }
        else if (flow.screen() == Screen::Result && result_time < result_deaf_time)
        {
            result_time += frame;
        }
        else
        {
            const Screen before = flow.screen();
            const std::size_t cursor_before = flow.cursor();
            flow.input(menu_input);
            const int language_step = flow.take_language_step();
            if (language_step != 0)
            {
                step_language(assets, language_step);
            }
            play_menu_sound(sounds, menu_input, before != flow.screen() || language_step != 0,
                            cursor_before != flow.cursor());
            if (before == Screen::HighScores && flow.screen() != Screen::HighScores)
            {
                fresh_record.reset();
            }
            title_time = flow.screen() == Screen::Title && before == Screen::Title
                             ? title_time + frame
                             : 0.0;
            credits_time = flow.screen() == Screen::Credits && before == Screen::Credits
                               ? credits_time + frame
                               : 0.0;
            if (flow.screen() == Screen::Result)
            {
                result_time += frame;
            }
        }

        if (flow.screen() == Screen::Controls && !controls_menu)
        {
            controls_menu.emplace(controls, config.config().pad_layout);
            controls_menu->set_gamepad(gamepads.connected());
        }

        BeginDrawing();
        switch (flow.screen())
        {
        case Screen::Title:
            ce::render::draw_title(screen_art, title_time);
            break;
        case Screen::MainMenu:
            ce::render::draw_main_menu(flow, progress.points);
            break;
        case Screen::Settings:
            ce::render::draw_settings(flow, ce::core::tr("language.name"));
            break;
        case Screen::MinigameList:
            ce::render::draw_minigame_list(flow, screen_art);
            break;
        case Screen::NameEntry:
            if (pending_record)
            {
                ce::render::draw_name_entry(pending_record->entry, pending_record->points,
                                            pending_record->place, GetTime());
            }
            break;
        case Screen::HighScores:
        {
            const std::string_view id = flow.records_minigame().id;
            std::optional<std::size_t> fresh;
            if (fresh_record && fresh_record->first == id)
            {
                fresh = fresh_record->second;
            }
            ce::render::draw_high_scores(flow, records.table(id), fresh);
            break;
        }
        case Screen::Controls:
            ce::render::draw_controls(*controls_menu, config.config().pad_layout, gamepads.name());
            break;
        case Screen::Minigame:
            if (running)
            {
                running->draw(
                    ce::core::control_labels(controls, hint_gamepad, config.config().pad_layout),
                    clock.alpha());
            }
            break;
        case Screen::Credits:
            ce::render::draw_credits(credits_time);
            break;
        case Screen::Result:
            ce::render::draw_result(result, screen_art, result_time);
            break;
        case Screen::Quit:
            ClearBackground(BLACK);
            break;
        }
        progress_note_time = std::max(0.0, progress_note_time - frame);
        ce::render::draw_gamepad_note(progress_note_time > 0.0 ? progress_note : gamepads.note());
        draw_config_note(config, since_reload);
        ce::app::draw_dev_strip(running ? &running->game() : nullptr, window_width, frames);
        EndDrawing();
    }
}

} // namespace

int main(int argc, char** argv)
{
    try
    {
        const Options options = parse_options(argc, argv);
        const fs::path assets = find_assets(options);
        const ce::app::MinigameModule* module = ce::app::find_minigame(options.minigame);
        bool perf_ok = true;
        if (module == nullptr)
        {
            throw std::invalid_argument("unknown mini-game " + options.minigame);
        }
        const bool scripted = options.script || options.perf || options.screens;
        std::string language = options.lang.value_or(scripted ? "ru" : saved_language());
        if (language.empty())
        {
            language = ce::core::system_language();
        }
        set_language(assets, language);
        // Scripts play with the numbers from the code, so the shots do not depend on the
        // game config; the game itself watches assets/config.txt.
        std::optional<ce::core::ConfigWatcher> config;
        std::unique_ptr<ce::render::MinigamePlay> minigame;
        if (options.script || options.perf)
        {
            ce::core::MinigameSetup setup;
            setup.start_level = options.level - 1;
            // A record to beat in the shots, so the top line shows whose it is.
            setup.record = 100;
            setup.record_holder = "ПОЛИНА";
            setup.guests =
                ce::core::hall_guests(load_game_cast(assets), module->info->id, all_open());
            minigame = module->start(assets, ce::core::KvDocument{}, setup);
        }
        else if (!options.screens)
        {
            config.emplace(assets / "config.txt", ce::app::minigame_infos());
        }

        const std::string title = std::string{ce::core::game_title()} + " " +
                                  std::string{ce::core::game_version()} +
                                  (ce::app::dev_tools() ? " DEV" : "");
        unsigned int flags = FLAG_MSAA_4X_HINT;
        if (scripted)
        {
            flags |= FLAG_WINDOW_HIDDEN;
        }
        else
        {
            // Frames follow the screen refresh: no torn or doubled frames (CEL-00069).
            flags |= FLAG_VSYNC_HINT;
        }
        SetConfigFlags(flags);
        SetTraceLogLevel(scripted ? LOG_WARNING : LOG_INFO);
        InitWindow(window_width, window_height, title.c_str());
        if (!IsWindowReady())
        {
            throw std::runtime_error("cannot open a window");
        }
        // --perf measures the frames themselves, without waiting for the next one. The game
        // waits for the screen (VSync); the limit is only a guard in case the driver does
        // not, set above the refresh rate so it never makes a frame miss the screen.
        SetTargetFPS(options.perf ? 0
                                  : 2 * std::max(60, GetMonitorRefreshRate(GetCurrentMonitor())));
        // Esc goes back in the menus and leaves a mini-game; "Quit" in the menu closes.
        SetExitKey(KEY_NULL);

        try
        {
            const ce::render::GameFont font{assets};
            if (options.script)
            {
                ce::app::run_script(*minigame, *options.script, options.shots);
            }
            else if (options.perf)
            {
                perf_ok = report_perf(*options.perf, ce::app::run_perf(*minigame, *options.perf),
                                      options.perf_budget);
            }
            else if (options.screens)
            {
                ce::app::save_screens(ce::app::minigame_infos(), assets, *options.screens);
            }
            else
            {
                play(assets, *config, options.level - 1);
            }
        }
        catch (...)
        {
            minigame.reset();
            CloseWindow();
            throw;
        }
        minigame.reset();
        CloseWindow();
        if (!perf_ok)
        {
            return 1;
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
