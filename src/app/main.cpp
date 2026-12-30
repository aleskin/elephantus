#include "app/desktop.hpp"
#include "app/dev_tools.hpp"
#include "app/game_app.hpp"
#include "app/minigames.hpp"
#include "app/options.hpp"
#include "app/player_files.hpp"
#include "app/screen_shots.hpp"
#include "app/script_run.hpp"
#include "core/game_info.hpp"
#include "core/party/cast.hpp"
#include "core/party/progress.hpp"
#include "core/settings/config.hpp"
#include "core/text/kv_file.hpp"
#include "core/text/lang.hpp"
#include "core/time/frame_stats.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

namespace
{

namespace fs = std::filesystem;
namespace core = ce::core;
namespace render = ce::render;
using namespace ce::app;

constexpr int window_width = 1280;
constexpr int window_height = 720;

// Every mini-game open: for the scripts and the shots.
core::Progress all_open()
{
    core::Progress progress;
    for (const core::MinigameInfo& info : minigame_infos())
    {
        progress.unlock(info.id);
    }
    return progress;
}

// Prints the frame times of a --perf run; false when they are over the budget.
bool report_perf(const fs::path& script, const core::FrameStats& stats, double budget_ms)
{
    const double p95 = stats.percentile(0.95) * 1000.0;
    const bool ok = p95 <= budget_ms;
    std::cout << std::fixed << std::setprecision(2) << "perf: " << script.stem().string()
              << ": frames " << stats.count() << ", mean " << stats.mean() * 1000.0 << " ms, 95% "
              << p95 << " ms, worst " << stats.worst() * 1000.0 << " ms"
              << (ok ? "" : "  OVER BUDGET") << " (budget " << budget_ms << " ms)" << std::endl;
    return ok;
}

} // namespace

int main(int argc, char** argv)
{
    // A script has nobody to press "OK".
    bool scripted = false;
    try
    {
        const Options options = parse_options(argc, argv);
        scripted = options.script || options.perf || options.screens;
        const fs::path assets = find_assets(options);
        const MinigameModule* module = find_minigame(options.minigame);
        bool perf_ok = true;
        if (module == nullptr)
        {
            throw std::invalid_argument("unknown mini-game " + options.minigame);
        }
        std::string language = options.lang.value_or(scripted ? "ru" : saved_language());
        if (language.empty())
        {
            language = core::system_language();
        }
        set_language(assets, language);
        // Scripts play with the numbers from the code, so the shots do not depend on the
        // game config; the game itself watches assets/config.txt.
        std::optional<core::ConfigWatcher> config;
        std::unique_ptr<render::MinigamePlay> minigame;
        if (options.script || options.perf)
        {
            core::MinigameSetup setup;
            setup.players = core::players_of(module->info->style);
            setup.start_level = options.level - 1;
            // A record to beat in the shots, so the top line shows whose it is.
            setup.record = 100;
            setup.record_holder = "ПОЛИНА";
            setup.guests = core::hall_guests(load_game_cast(assets), module->info->id, all_open());
            minigame = module->start(assets, core::KvDocument{}, setup);
        }
        else if (!options.screens)
        {
            config.emplace(assets / "config.txt", minigame_infos());
        }

        const std::string title = std::string{core::game_title()} + " " +
                                  std::string{core::game_version()} + (dev_tools() ? " DEV" : "");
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
        // The first title names the window class on X11: the desktop matches it with StartupWMClass
        // of the .desktop file, so it must not change with the version.
        InitWindow(window_width, window_height, std::string{core::game_title()}.c_str());
        if (!IsWindowReady())
        {
            throw std::runtime_error("cannot open a window");
        }
        SetWindowTitle(title.c_str());
        set_window_icon(assets);
        // --perf measures the frames themselves, without waiting for the next one. The game
        // waits for the screen (VSync); the limit is only a guard in case the driver does
        // not, set above the refresh rate so it never makes a frame miss the screen.
        SetTargetFPS(options.perf ? 0
                                  : 2 * std::max(60, GetMonitorRefreshRate(GetCurrentMonitor())));
        // Esc goes back in the menus and leaves a mini-game; "Quit" in the menu closes.
        SetExitKey(KEY_NULL);

        try
        {
            const render::GameFont font{assets};
            if (options.script)
            {
                run_script(*minigame, *options.script, options.shots);
            }
            else if (options.perf)
            {
                perf_ok = report_perf(*options.perf, run_perf(*minigame, *options.perf),
                                      options.perf_budget);
            }
            else if (options.screens)
            {
                save_screens(minigame_infos(), assets, *options.screens);
            }
            else
            {
                GameApp{assets, *config, options.minigame, options.level - 1}.run();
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
        if (!scripted)
        {
            show_fatal_error(error.what());
        }
        return 1;
    }
    return 0;
}
