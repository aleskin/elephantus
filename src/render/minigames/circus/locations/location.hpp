#pragma once

#include "core/minigames/circus/level/level.hpp"
#include "render/minigames/common/circus_hall.hpp"
#include "render/minigames/common/stage.hpp"
#include "render/sprites.hpp"

#include <string_view>

namespace ce::render::circus
{

// What a place may need besides the level: the spectators' pictures, where the camera is, time,
// where the elephant's line is, who cheers.
struct PlaceContext
{
    Audience& audience;
    float focus_x;
    double time;
    StageLine stage;
    HallCheer cheer{};
};

// The look of a place: floor, walls, background; what lies on the path - on `stage`. Drawn
// inside BeginMode3D.
// A new place = a new file in render/minigames/circus/locations/ + one line in the registry.
struct LocationView
{
    std::string_view name;
    void (*draw)(const core::circus::LevelData& level, const PlaceContext& context);
};

// nullptr if there is no view for this location name.
const LocationView* find_location(std::string_view name);

void draw_arena(const core::circus::LevelData& level, const PlaceContext& context);

} // namespace ce::render::circus
