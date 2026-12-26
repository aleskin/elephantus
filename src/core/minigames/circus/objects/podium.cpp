#include "core/minigames/circus/objects/podium.hpp"

namespace ce::core::circus
{

double Podium::left() const
{
    return x - width / 2.0;
}

double Podium::right() const
{
    return x + width / 2.0;
}

} // namespace ce::core::circus
