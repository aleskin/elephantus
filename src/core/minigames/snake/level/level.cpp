#include "core/minigames/snake/level/level.hpp"

#include <algorithm>

namespace ce::core::snake
{

namespace
{

Place parse_place(const KvSection& section)
{
    const std::string place = section.require_text("place");
    if (place == "low")
    {
        return Place::Low;
    }
    if (place == "middle")
    {
        return Place::Middle;
    }
    if (place == "top")
    {
        return Place::Top;
    }
    throw KvError(section.find("place")->line,
                  "unknown place '" + place + "', use low, middle or top");
}

Look parse_look(const KvSection& section, Place place)
{
    const std::string look = section.text("look", "plain");
    if (look == "plain")
    {
        return Look::Plain;
    }
    if (look == "ring")
    {
        if (place != Place::Low)
        {
            throw KvError(section.find("look")->line,
                          "the pair flies through the ring: use it with place = low");
        }
        return Look::Ring;
    }
    if (look != "feather")
    {
        throw KvError(section.find("look")->line,
                      "unknown look '" + look + "', use feather or ring");
    }
    if (place != Place::Top)
    {
        throw KvError(section.find("look")->line,
                      "the feather floats high: use it with place = top");
    }
    return Look::Feather;
}

void check_inside(const KvSection& section, double x, double length)
{
    if (x < 0.0 || x > length)
    {
        throw KvError(section.find("x")->line, "x must be between 0 and the level length");
    }
}

Podium parse_podium(const KvSection& section)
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

} // namespace

bool overlaps(Span a, Span b)
{
    return a.bottom < b.top && b.bottom < a.top;
}

double Obstacle::width() const
{
    switch (place)
    {
    case Place::Low:
        return low_width;
    case Place::Middle:
        return bar_width;
    case Place::Top:
        return top_width;
    }
    return low_width;
}

double Obstacle::left() const
{
    return x - width() / 2.0;
}

double Obstacle::right() const
{
    return x + width() / 2.0;
}

bool Obstacle::blocks(Span body) const
{
    switch (place)
    {
    case Place::Low:
        return overlaps(body, {0.0, low_height});
    case Place::Middle:
        return overlaps(body, bar) || overlaps(body, {gate_top, ceiling});
    case Place::Top:
        return overlaps(body, {top_bottom, ceiling});
    }
    return false;
}

double Podium::left() const
{
    return x - width / 2.0;
}

double Podium::right() const
{
    return x + width / 2.0;
}

LevelData parse_level(const KvDocument& document)
{
    reject_loose_keys(document, "level");

    const std::vector<const KvSection*> headers = document.all("level");
    if (headers.empty())
    {
        throw KvError(0, "missing [level] section");
    }
    if (headers.size() > 1)
    {
        throw KvError(headers[1]->line(), "only one [level] section is allowed");
    }
    const KvSection& header = *headers.front();

    LevelData level;
    level.title = header.text("title", "");
    level.length = header.require_number("length");
    if (level.length <= 0.0)
    {
        throw KvError(header.find("length")->line, "length must be above zero");
    }
    level.start_x = header.number("start", 0.0);
    if (level.start_x < 0.0 || level.start_x >= level.length)
    {
        throw KvError(header.find("start")->line, "start must be inside the level");
    }
    level.speed_up = header.number("speed_up", 0.0);
    if (level.speed_up < 0.0)
    {
        throw KvError(header.find("speed_up")->line, "speed_up must not be below zero");
    }

    bool has_feather = false;
    for (const KvSection& section : document.sections)
    {
        if (section.name().empty() || &section == &header)
        {
            continue;
        }
        if (section.name() == "obstacle")
        {
            Obstacle obstacle;
            obstacle.place = parse_place(section);
            obstacle.look = parse_look(section, obstacle.place);
            if (obstacle.look == Look::Feather)
            {
                if (has_feather)
                {
                    throw KvError(section.find("look")->line, "only one feather per level");
                }
                has_feather = true;
            }
            obstacle.x = section.require_number("x");
            check_inside(section, obstacle.x, level.length);
            level.obstacles.push_back(obstacle);
        }
        else if (section.name() == "podium")
        {
            if (level.podium)
            {
                throw KvError(section.line(), "only one [podium] per level");
            }
            Podium podium = parse_podium(section);
            check_inside(section, podium.x, level.length);
            if (podium.right() > level.length)
            {
                throw KvError(section.find("x")->line, "podium goes past the level end");
            }
            level.podium = podium;
        }
        else
        {
            throw KvError(section.line(), "unknown section [" + section.name() + "]");
        }
    }
    std::stable_sort(level.obstacles.begin(), level.obstacles.end(),
                     [](const Obstacle& a, const Obstacle& b)
                     {
                         return a.x < b.x;
                     });
    return level;
}

LevelData load_level(const std::filesystem::path& path)
{
    return with_file_name(path,
                          [&path]
                          {
                              return parse_level(load_kv_file(path));
                          });
}

} // namespace ce::core::snake
