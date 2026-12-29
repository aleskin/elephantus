#pragma once

#include "core/minigames/circus/objects/hoop.hpp"
#include "core/minigames/circus/objects/podium.hpp"
#include "render/minigames/common/props.hpp"

namespace ce::render::circus
{

// Draw the level's objects inside BeginMode3D. One function per kind of object.
void draw_hoop(const core::circus::Hoop& hoop, Props& props);
void draw_podium(const core::circus::Podium& podium, Props& props, bool with_cup);

} // namespace ce::render::circus
