#pragma once

#include "core/time/frame_stats.hpp"
#include "render/minigame_play.hpp"

#include <filesystem>

namespace ce::app
{

// Plays a script against a mini-game (its first player) with a fixed step and saves the
// requested frames as PNG files <shots_dir>/<script name>_<shot name>.png. The window
// must be open.
void run_script(render::MinigamePlay& play, const std::filesystem::path& script_path,
                const std::filesystem::path& shots_dir);

// Plays a script like run_script, but draws every frame on the screen as the game does (60
// frames a second of game time) and measures how long each frame takes to draw, the video
// card included. The window must be open.
core::FrameStats run_perf(render::MinigamePlay& play, const std::filesystem::path& script_path);

} // namespace ce::app
