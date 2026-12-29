#pragma once

#include "core/text/kv_file.hpp"

#include <string>

namespace ce::core
{

// The keys of [level] every mini-game with levels has.
struct LevelHeader
{
    const KvSection* section = nullptr; // in the document it was read from
    std::string title;
    std::string music; // assets/sounds/music/<music>.ogg, empty - silence
    double length = 0.0;
    double start_x = 0.0;
    double speed_up = 0.0;
};

// Throws KvError when there is not exactly one [level] or a number makes no sense.
LevelHeader parse_level_header(const KvDocument& document);

// [podium] section: x (required), width, height; each mini-game has its own default size.
template <typename Podium> Podium parse_podium(const KvSection& section)
{
    Podium podium;
    podium.x = section.require_number("x");
    podium.width = section.number("width", Podium::default_width);
    podium.height = section.number("height", Podium::default_height);
    if (podium.width <= 0.0)
    {
        throw KvError(section.find("width")->line, "podium width must be above zero");
    }
    if (podium.height <= 0.0)
    {
        throw KvError(section.find("height")->line, "podium height must be above zero");
    }
    return podium;
}

} // namespace ce::core
