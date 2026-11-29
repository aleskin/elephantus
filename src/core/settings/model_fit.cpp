#include "core/settings/model_fit.hpp"

#include <array>
#include <string_view>

namespace ce::core
{

namespace
{

constexpr std::array<std::string_view, 5> keys = {"scale", "turn", "x", "y", "z"};

bool known(std::string_view key)
{
    for (const std::string_view name : keys)
    {
        if (name == key)
        {
            return true;
        }
    }
    return false;
}

} // namespace

ModelFit read_model_fit(const KvDocument& document)
{
    ModelFit fit;
    for (const KvSection& section : document.sections)
    {
        if (!section.name().empty())
        {
            throw KvError(section.line(), "no sections here, only scale, turn, x, y, z");
        }
        for (const KvEntry& entry : section.entries())
        {
            if (!known(entry.key))
            {
                throw KvError(entry.line, "unknown key '" + entry.key + "'");
            }
        }
        fit.scale = section.number("scale", fit.scale);
        fit.turn = section.number("turn", fit.turn);
        fit.x = section.number("x", fit.x);
        fit.y = section.number("y", fit.y);
        fit.z = section.number("z", fit.z);
        if (fit.scale <= 0.0)
        {
            const KvEntry* scale = section.find("scale");
            throw KvError(scale != nullptr ? scale->line : 0, "scale must be above zero");
        }
    }
    return fit;
}

} // namespace ce::core
