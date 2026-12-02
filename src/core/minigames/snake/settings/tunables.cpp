#include "core/minigames/snake/settings/tunables.hpp"

#include <algorithm>
#include <cmath>

namespace ce::core::snake
{

int Tunables::move_score(int obstacles, int speed_ups) const
{
    const double points = move_points + speed_bonus * std::max(0, speed_ups);
    return static_cast<int>(std::lround(obstacles > 0 ? points * obstacle_multiplier : points));
}

int Tunables::attempt_count() const
{
    return std::max(1, static_cast<int>(std::lround(attempts)));
}

} // namespace ce::core::snake
