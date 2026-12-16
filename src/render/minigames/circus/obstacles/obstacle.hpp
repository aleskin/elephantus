#pragma once

#include "core/minigames/circus/objects/hoop.hpp"
#include "render/minigames/common/props.hpp"

#include <string_view>

namespace ce::render::circus
{

// The look of a hoop obstacle, drawn inside BeginMode3D (CEL-00076). The stand has a ring to
// jump through; the drum and the feather have none - salto over them. A new look = a new file in
// render/minigames/circus/obstacles/ + one line in the registry + its name in
// core/minigames/circus/objects/hoop.cpp.
struct HoopLook
{
    std::string_view name;
    void (*draw)(const core::circus::Hoop& hoop, Props& props);
};

// nullptr if there is no view for this look name.
const HoopLook* find_hoop_look(std::string_view name);

// Owner (2026-12-16): no picture may cut through the elephant in a jump. Things on the floor
// stand behind the path, behind the elephant's ears: it flies in front of them, never through.
constexpr float behind_the_elephant = -0.65f;

// Parts every look shares: the ring across the path and the pole that holds it.
void draw_ring(const core::circus::Hoop& hoop);
void draw_pole(const core::circus::Hoop& hoop);

void draw_hoop_on_stand(const core::circus::Hoop& hoop, Props& props);
void draw_hoop_on_drum(const core::circus::Hoop& hoop, Props& props);
void draw_hoop_with_feather(const core::circus::Hoop& hoop, Props& props);

} // namespace ce::render::circus
