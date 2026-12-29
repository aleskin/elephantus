#pragma once

#include "core/input/controls.hpp"
#include "core/minigames/circus/world/world.hpp"
#include "render/minigames/common/hud_parts.hpp"

#include <string_view>

namespace ce::render::circus
{

// Text over the scene: which keys to press (`labels`, as the player set them), the level
// number, and what just happened (fell — the level starts over, the level is done — press A).
// `holder` is written after the record: whose it is, empty while this run holds it.
void draw_hud(const core::circus::World& world, const hud::RunView& run,
              const core::ButtonLabels& labels, std::string_view holder);

} // namespace ce::render::circus
