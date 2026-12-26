#pragma once

#include "core/party/cast.hpp"
#include "render/minigames/common/circus_hall.hpp"
#include "render/sprites.hpp"

#include <filesystem>
#include <vector>

namespace ce::render
{

// The pictures a circus scene puts on the stage, cut out of the AI pictures Polina chose
// (CEL-00115). A missing folder leaves its set empty and the scene draws a stand-in.
struct Props
{
    Props(const std::filesystem::path& assets, const std::vector<core::Character>& guests)
        : audience(assets, guests)
        , feather(assets / "sprites" / "feather")
        , cup(assets / "sprites" / "podium")
        , mice(assets / "sprites" / "mouse_poses")
        , clown(assets / "sprites" / "clown")
        , drum(assets / "sprites" / "drum")
        , felt(assets / "sprites" / "felt")
        , elephant(assets / "sprites" / "elephant_poses")
        , snake(assets / "sprites" / "snake_poses")
        , parrot(assets / "sprites" / "parrot_poses")
    {
    }

    Audience audience;
    SpriteSet feather;
    SpriteSet cup;
    SpriteSet mice;
    SpriteSet clown;
    SpriteSet drum;
    SpriteSet felt;
    SpriteSet elephant;
    SpriteSet snake;
    SpriteSet parrot;
};

} // namespace ce::render
