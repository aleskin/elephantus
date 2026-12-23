#include "core/game_info.hpp"

#include <array>

namespace ce::core
{

std::string_view game_title()
{
    return "Elephantus";
}

std::string_view game_version()
{
    return CE_VERSION;
}

std::span<const CreditsLine> game_credits()
{
    static constexpr std::array<CreditsLine, 3> lines = {
        CreditsLine{"credits.made_by", true}, CreditsLine{"credits.papa"},
        CreditsLine{"credits.polina"}};
    return lines;
}

} // namespace ce::core
