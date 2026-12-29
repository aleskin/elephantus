#include "core/minigames/circus/game/game.hpp"

#include <cmath>

namespace ce::core::circus
{

LevelData Rules::load_level(const std::filesystem::path& path)
{
    return circus::load_level(path);
}

int Rules::points(const Event& event, const Tunables& tunables)
{
    if (event.kind == EventKind::FoodEaten)
    {
        return static_cast<int>(std::lround(tunables.food_points));
    }
    return event.kind == EventKind::SaltoDone
               ? tunables.salto_score(event.hoops, event.speed_ups) + event.exactness
               : 0;
}

bool Rules::finished(const Event& event)
{
    return event.kind == EventKind::LevelFinished;
}

} // namespace ce::core::circus
