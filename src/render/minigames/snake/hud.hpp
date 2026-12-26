#pragma once

#include "core/input/controls.hpp"
#include "core/minigames/snake/game/game.hpp"

#include <string_view>

namespace ce::render::snake
{

// Points, attempts as faces, the button hints and the big messages over the scene.
// `holder` - the name with the record, empty while this run holds it.
void draw_hud(const core::snake::Game& game, const core::ButtonLabels& labels,
              std::string_view holder);

} // namespace ce::render::snake
