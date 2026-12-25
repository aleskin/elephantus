#include "core/minigames/circus/objects/mice.hpp"

namespace ce::core::circus
{

Mice parse_mice(const KvSection& section)
{
    Mice mice;
    mice.x = section.require_number("x");
    mice.behind = section.number("behind", Mice::default_behind);
    mice.gain = section.number("gain", Mice::default_gain);
    if (mice.behind <= 0.0)
    {
        throw KvError(section.find("behind")->line, "mice behind must be above zero");
    }
    if (mice.gain <= 0.0)
    {
        throw KvError(section.find("gain")->line, "mice gain must be above zero");
    }
    return mice;
}

double MicePack::back() const
{
    return front - Mice::length;
}

} // namespace ce::core::circus
