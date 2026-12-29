#include "core/minigames/circus/objects/clown.hpp"

#include <cmath>
#include <sstream>
#include <string>

namespace ce::core::circus
{

Podium Clown::lying_at(double x) const
{
    return Podium{x, lying_width, lying_height};
}

Clown parse_clown(const KvSection& section)
{
    Clown clown;
    const double hearts = section.number("hearts", Clown::default_hearts);
    if (hearts < 1.0 || hearts != std::floor(hearts))
    {
        throw KvError(section.find("hearts")->line, "hearts must be a whole number, 1 or more");
    }
    clown.hearts = static_cast<int>(hearts);
    clown.ahead = section.number("ahead", Clown::default_ahead);
    if (clown.ahead <= 0.0)
    {
        throw KvError(section.find("ahead")->line, "clown ahead must be above zero");
    }
    clown.reach = section.number("reach", Clown::default_reach);
    if (clown.reach <= 0.0)
    {
        throw KvError(section.find("reach")->line, "clown reach must be above zero");
    }
    return clown;
}

ClownStage parse_clown_stage(const KvSection& section)
{
    ClownStage stage;
    if (const KvEntry* throws = section.find("throws"))
    {
        std::istringstream words{throws->value};
        std::string word;
        while (words >> word)
        {
            const double x = parse_number(KvEntry{throws->key, word, throws->line});
            if (x <= 0.0 || (!stage.throws.empty() && x <= stage.throws.back()))
            {
                throw KvError(throws->line, "throws must be above zero and growing");
            }
            stage.throws.push_back(x);
        }
    }
    // The same keys as [mice], with `mice` for its x.
    KvSection mice{section.name(), section.line()};
    for (const KvEntry& entry : section.entries())
    {
        if (entry.key == "mice")
        {
            mice.add(KvEntry{"x", entry.value, entry.line});
        }
        else if (entry.key == "lane" && entry.value == "elephant")
        {
            stage.mice_on_his_lane = true;
        }
        else if (entry.key != "x")
        {
            mice.add(entry);
        }
    }
    if (!mice.find("x"))
    {
        throw KvError(section.line(), "[stage] needs 'mice'");
    }
    stage.mice = parse_mice(mice);
    if (stage.mice.x <= 0.0)
    {
        throw KvError(mice.find("x")->line, "the mice must set off after the stage start");
    }
    return stage;
}

} // namespace ce::core::circus
