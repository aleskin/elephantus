#include "core/minigames/circus/settings/tunables.hpp"

#include <algorithm>
#include <cmath>

namespace ce::core::circus
{

double Tunables::jump_speed() const
{
    return std::sqrt(2.0 * gravity * jump_height);
}

double Tunables::air_time() const
{
    return 2.0 * jump_speed() / gravity;
}

double Tunables::time_down_to(double height) const
{
    const double v = jump_speed();
    return (v + std::sqrt(std::max(0.0, v * v - 2.0 * gravity * height))) / gravity;
}

int Tunables::salto_score(int hoops, int speed_ups) const
{
    const double points = salto_points + speed_bonus * static_cast<double>(speed_ups);
    return static_cast<int>(std::lround(points * (hoops > 0 ? hoop_multiplier : 1.0)));
}

int Tunables::exactness(double miss) const
{
    if (miss <= perfect_share)
    {
        return 3;
    }
    return miss <= good_share ? 2 : 1;
}

int Tunables::attempt_count() const
{
    return std::max(1, static_cast<int>(std::lround(attempts)));
}

int Tunables::backward_slowdown_steps() const
{
    return std::max(0, static_cast<int>(std::lround(backward_slowdown)));
}

} // namespace ce::core::circus
