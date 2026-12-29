#include "core/party/minigame.hpp"

#include <stdexcept>
#include <string>

namespace ce::core
{

int players_of(PlayStyle style)
{
    return style == PlayStyle::Together ? 2 : 1;
}

bool fits(PlayStyle style, MinigameSetup setup)
{
    if (style == PlayStyle::Turns)
    {
        return setup.players == 1;
    }
    return setup.players >= 2 && setup.players <= max_players;
}

int Minigame::level_count() const
{
    return 1;
}

int Minigame::level() const
{
    return 0;
}

void Minigame::go_to_level(int index)
{
    if (index != 0)
    {
        throw std::out_of_range("no level " + std::to_string(index + 1));
    }
}

} // namespace ce::core
