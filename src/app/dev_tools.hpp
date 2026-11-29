#pragma once

#include "core/party/minigame.hpp"
#include "core/time/frame_stats.hpp"

namespace ce::app
{

// True in the dev build (circus_elephant_dev, CE_DEV_TOOLS): the tools for trying any level
// fast. The game build for Polina has none of them.
bool dev_tools();

// Dev build, in a mini-game: keys 1..9 start that level at once, R starts this level again.
void dev_level_keys(core::Minigame& game);

// Dev build: a "DEV" strip on top of every screen; in a mini-game - its keys; frames per
// second and the slowest frame of the last second, once they are counted.
void draw_dev_strip(const core::Minigame* game, int window_width,
                    const core::FrameMeter& frames = {});

} // namespace ce::app
