#include "app/script_run.hpp"

#include "app/dev_tools.hpp"
#include "app/save_picture.hpp"

#include "core/input/controls.hpp"
#include "core/input/input_frame.hpp"
#include "core/script/script.hpp"
#include "core/time/fixed_step.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <span>
#include <string>

namespace ce::app
{

namespace
{

void save_frame(render::MinigamePlay& play, RenderTexture2D target,
                const std::filesystem::path& path)
{
    BeginTextureMode(target);
    play.draw(core::control_labels(core::default_controls(core::PadLayout::Nintendo), false,
                                   core::PadLayout::Nintendo),
              1.0);
    draw_dev_strip(&play.game(), target.texture.width);
    EndTextureMode();
    save_picture(target, path);
}

// Waits until the video card has drawn the frame: reading back one pixel cannot happen
// before that.
void wait_for_video_card()
{
    rlDrawRenderBatchActive();
    unsigned char* pixel = rlReadScreenPixels(1, 1);
    MemFree(pixel);
}

using PlayerTrackers = std::array<core::InputTracker, core::max_players>;

void step_players(core::Minigame& game, core::ScriptPlayer& script, PlayerTrackers& trackers,
                  double dt)
{
    std::array<core::InputFrame, core::max_players> frames;
    for (std::size_t i = 0; i < frames.size(); ++i)
    {
        frames[i] = trackers[i].next(script.buttons(i));
    }
    const auto players = static_cast<std::size_t>(core::players_of(game.info().style));
    game.step(std::span{frames}.first(players), dt);
}

core::ScriptPlayer start_script(render::MinigamePlay& play, const std::filesystem::path& path,
                                const core::FixedStep& clock)
{
    core::ScriptPlayer player{core::load_script(path, 1.0 / clock.dt())};
    if (player.level())
    {
        play.game().go_to_level(*player.level() - 1);
    }
    return player;
}

} // namespace

void run_script(render::MinigamePlay& play, const std::filesystem::path& script_path,
                const std::filesystem::path& shots_dir)
{
    const core::FixedStep clock;
    core::ScriptPlayer player = start_script(play, script_path, clock);
    std::filesystem::create_directories(shots_dir);
    const std::string prefix = script_path.stem().string() + "_";

    const RenderTexture2D target = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());
    PlayerTrackers trackers;
    try
    {
        for (; !player.done(); player.next())
        {
            step_players(play.game(), player, trackers, clock.dt());
            for (const std::string& name : player.shots())
            {
                save_frame(play, target, shots_dir / (prefix + name + ".png"));
            }
        }
    }
    catch (...)
    {
        UnloadRenderTexture(target);
        throw;
    }
    UnloadRenderTexture(target);
}

core::FrameStats run_perf(render::MinigamePlay& play, const std::filesystem::path& script_path)
{
    const core::FixedStep clock;
    core::ScriptPlayer player = start_script(play, script_path, clock);
    const core::ButtonLabels labels = core::control_labels(
        core::default_controls(core::PadLayout::Nintendo), false, core::PadLayout::Nintendo);
    const int steps_per_frame = static_cast<int>(std::lround(1.0 / (clock.dt() * 60.0)));
    PlayerTrackers trackers;
    core::FrameStats stats;
    for (int step = 0; !player.done(); player.next(), ++step)
    {
        step_players(play.game(), player, trackers, clock.dt());
        if (step % steps_per_frame != 0)
        {
            continue;
        }
        const auto start = std::chrono::steady_clock::now();
        BeginDrawing();
        play.draw(labels, 1.0);
        wait_for_video_card();
        EndDrawing();
        const std::chrono::duration<double> took = std::chrono::steady_clock::now() - start;
        stats.add(took.count());
    }
    return stats;
}

} // namespace ce::app
