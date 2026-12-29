#include "core/minigames/circus/level/level.hpp"

#include "core/minigames/common/level_header.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <variant>

namespace ce::core::circus
{

namespace
{

constexpr std::array<std::string_view, 2> known_locations = {"arena", street_location};

} // namespace

bool is_known_location(std::string_view name)
{
    return std::find(known_locations.begin(), known_locations.end(), name) != known_locations.end();
}

bool LevelData::street() const
{
    return location == street_location;
}

LevelData parse_level(const KvDocument& document)
{
    const LevelHeader common = parse_level_header(document);
    const KvSection& header = *common.section;

    LevelData level;
    level.title = common.title;
    level.music = common.music;
    level.length = common.length;
    level.start_x = common.start_x;
    level.speed_up = common.speed_up;
    level.location = header.require_text("location");
    if (!is_known_location(level.location))
    {
        throw KvError(header.find("location")->line, "unknown location '" + level.location + "'");
    }
    const double seed = header.number("seed", 0.0);
    if (seed < 0.0 || seed != std::floor(seed) || seed > 1e15)
    {
        throw KvError(header.find("seed")->line, "seed must be a whole number, 0 or more");
    }
    level.seed = static_cast<std::uint64_t>(seed);

    bool has_podium = false;
    bool has_feather = false;
    std::vector<ClownStage> stages;
    std::vector<int> stage_lines;
    for (const KvSection& section : document.sections)
    {
        if (section.name().empty() || &section == &header)
        {
            continue;
        }
        if (section.name() == "clown")
        {
            if (level.clown)
            {
                throw KvError(section.line(), "only one [clown] per level");
            }
            level.clown = parse_clown(section);
            continue;
        }
        if (section.name() == "stage")
        {
            stages.push_back(parse_clown_stage(section));
            const bool aimed = stages.back().mice_on_his_lane;
            if (stages.back().mice.lane || (aimed && !level.street()))
            {
                throw KvError(section.find("lane")->line,
                              "mice of a [stage]: lane = elephant or all, only on the street");
            }
            stage_lines.push_back(section.line());
            continue;
        }
        std::optional<LevelObject> object = parse_object(section);
        if (!object)
        {
            throw KvError(section.line(), "unknown section [" + section.name() + "]");
        }
        const Mice* mice = std::get_if<Mice>(&*object);
        if (mice == nullptr && std::holds_alternative<Food>(*object) != level.street())
        {
            throw KvError(section.line(),
                          "only [food] and [mice] on the street, [food] only there");
        }
        if (mice != nullptr && mice->lane && !level.street())
        {
            throw KvError(section.find("lane")->line, "lanes are only on the street");
        }
        const double x = object_x(*object);
        if (x < 0.0 || x > level.length)
        {
            throw KvError(section.find("x")->line, "x must be between 0 and the level length");
        }
        if (const Podium* podium = std::get_if<Podium>(&*object))
        {
            if (has_podium)
            {
                throw KvError(section.line(), "only one [podium] per level");
            }
            has_podium = true;
            if (podium->right() > level.length)
            {
                throw KvError(section.find("x")->line, "podium goes past the level end");
            }
        }
        const Hoop* hoop = std::get_if<Hoop>(&*object);
        if (hoop && hoop->look == Hoop::feather_look)
        {
            if (has_feather)
            {
                throw KvError(section.find("look")->line, "only one feather per level");
            }
            has_feather = true;
        }
        level.objects.push_back(std::move(*object));
    }
    if (!stages.empty() && !level.clown)
    {
        throw KvError(stage_lines.front(), "[stage] without [clown]");
    }
    if (level.clown)
    {
        if (stages.empty())
        {
            throw KvError(document.first("clown")->line(), "[clown] needs at least one [stage]");
        }
        if (!level.objects.empty())
        {
            throw KvError(document.first("clown")->line(),
                          "a level with [clown] gets its objects from the stages");
        }
        level.clown->stages = std::move(stages);
    }
    std::stable_sort(level.objects.begin(), level.objects.end(),
                     [](const LevelObject& a, const LevelObject& b)
                     {
                         return object_x(a) < object_x(b);
                     });
    std::size_t hoop_index = 0;
    for (LevelObject& object : level.objects)
    {
        if (Hoop* hoop = std::get_if<Hoop>(&object))
        {
            if (hoop->look == Hoop::random_look)
            {
                hoop->look = std::string{pick_hoop_look(level.seed, hoop_index)};
            }
            ++hoop_index;
        }
    }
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

} // namespace ce::core::circus
