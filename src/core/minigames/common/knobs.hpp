#pragma once

#include "core/text/kv_file.hpp"

#include <string>
#include <string_view>

namespace ce::core
{

// One number of a mini-game in the game config: [section] key = value.
template <typename Tunables> struct Knob
{
    std::string_view section;
    std::string_view key;
    double Tunables::* value;
};

// Reads the mini-game's sections of the game config (those starting with `prefix`, e.g.
// "snake."): a missing key keeps the value from `tunables`, by default from the code; an unknown
// section or key is an error, and every number must be above zero. Other sections are not looked
// at.
template <typename Tunables, typename Knobs>
Tunables read_knobs(const KvDocument& config, std::string_view prefix, const Knobs& knobs,
                    Tunables tunables = {})
{
    for (const KvSection& section : config.sections)
    {
        if (!section.name().starts_with(prefix))
        {
            continue;
        }
        bool known = false;
        for (const auto& knob : knobs)
        {
            known = known || knob.section == section.name();
        }
        if (!known)
        {
            throw KvError(section.line(), "unknown section [" + section.name() + "]");
        }
        for (const KvEntry& entry : section.entries())
        {
            const Knob<Tunables>* found = nullptr;
            for (const auto& knob : knobs)
            {
                if (knob.section == section.name() && knob.key == entry.key)
                {
                    found = &knob;
                }
            }
            if (found == nullptr)
            {
                throw KvError(entry.line,
                              "unknown key '" + entry.key + "' in [" + section.name() + "]");
            }
            const double value = parse_number(entry);
            if (!(value > 0.0))
            {
                throw KvError(entry.line, entry.key + " must be above zero");
            }
            tunables.*(found->value) = value;
        }
    }
    return tunables;
}

} // namespace ce::core
