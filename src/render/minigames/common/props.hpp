#pragma once

#include "render/sprites.hpp"

#include <filesystem>

namespace ce::render
{

// The pictures a circus scene puts on the stage, cut out of the AI pictures Polina chose
// (CEL-00115). A missing folder leaves its set empty and the scene draws a stand-in.
struct Props
{
    explicit Props(const std::filesystem::path& assets)
        : audience(assets / "sprites" / "audience")
        , feather(assets / "sprites" / "feather")
        , cup(assets / "sprites" / "podium")
    {
    }

    SpriteSet audience;
    SpriteSet feather;
    SpriteSet cup;
};

} // namespace ce::render
