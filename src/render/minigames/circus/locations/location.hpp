#pragma once

#include "core/minigames/circus/level/level.hpp"
#include "render/minigames/common/circus_hall.hpp"
#include "render/minigames/common/props.hpp"
#include "render/minigames/common/stage.hpp"

#include <raylib.h>

#include <string_view>

namespace ce::render::circus
{

// What a place may need besides the level: the pictures, where the camera is, time,
// where the elephant's line is, who cheers.
struct PlaceContext
{
    Props& props;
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
void draw_street(const core::circus::LevelData& level, const PlaceContext& context);
// Who cheers shouts as in a comic book (CEL-00178), over the finished 3D picture seen by `camera`.
void draw_street_shouts(const PlaceContext& context, const Camera3D& camera);

} // namespace ce::render::circus
