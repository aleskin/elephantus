#pragma once

#include "core/minigames/chase/chase.hpp"

namespace ce::render::chase
{

// Over the maze: the lives, the score and the time; under it whose keys are whose; the big
// words before and after a round.
void draw_hud(const core::chase::ChaseMinigame& game);

} // namespace ce::render::chase
