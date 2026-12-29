#pragma once

#include "core/minigames/chase/chase.hpp"
#include "render/sprites.hpp"

#include <filesystem>

namespace ce::render::chase
{

struct Pictures
{
    explicit Pictures(const std::filesystem::path& assets)
        : felt(assets / "sprites" / "felt")
        , snake(assets / "sprites" / "snake")
        , parrot(assets / "sprites" / "parrot")
        , parrot_poses(assets / "sprites" / "parrot_poses")
    {
    }

    SpriteSet felt;
    SpriteSet snake;
    SpriteSet parrot;
    SpriteSet parrot_poses;
};

// The maze from above with everybody in it, the whole screen. `alpha` - how far the time is
// after the last logic step.
void draw_scene(const core::chase::ChaseMinigame& game, Pictures& pictures, double alpha);

} // namespace ce::render::chase
