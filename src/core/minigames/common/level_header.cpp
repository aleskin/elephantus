#include "core/minigames/common/level_header.hpp"

#include "core/minigames/common/campaign.hpp"

#include <vector>

namespace ce::core
{

LevelHeader parse_level_header(const KvDocument& document)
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

    LevelHeader level;
    level.section = &header;
    level.title = header.text("title", "");
    level.music = header.text("music", "");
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
    return level;
}

} // namespace ce::core
