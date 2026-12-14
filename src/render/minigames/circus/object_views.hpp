#pragma once

#include "core/minigames/circus/objects/level_object.hpp"
#include "render/minigames/common/props.hpp"

namespace ce::render::circus
{

// Draws one level object inside BeginMode3D. One function per kind of object.
void draw_object(const core::circus::LevelObject& object, Props& props);

void draw_hoop(const core::circus::Hoop& hoop, Props& props);
void draw_podium(const core::circus::Podium& podium, Props& props);

} // namespace ce::render::circus
