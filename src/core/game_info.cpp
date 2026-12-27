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
    static constexpr std::array lines = {CreditsLine{"credits.designer", true},
                                         CreditsLine{"credits.polina"},
                                         CreditsLine{"credits.artist", true},
                                         CreditsLine{"credits.polina"},
                                         CreditsLine{"credits.composer", true},
                                         CreditsLine{"credits.polina"},
                                         CreditsLine{"credits.programmer", true},
                                         CreditsLine{"credits.papa"},
                                         CreditsLine{"credits.producer", true},
                                         CreditsLine{"credits.papa"},
                                         CreditsLine{"credits.assistant", true},
                                         CreditsLine{"credits.mama"},
                                         CreditsLine{"credits.tester", true},
                                         CreditsLine{"credits.polina"},
                                         CreditsLine{"credits.papa"}};
    return lines;
}

} // namespace ce::core
