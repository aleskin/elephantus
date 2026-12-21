#include "core/minigames/snake/settings/config.hpp"

#include "core/minigames/common/knobs.hpp"

#include <array>

namespace ce::core::snake
{

namespace
{

constexpr std::array<Knob<Tunables>, 14> knobs = {{
    {"snake.pair", "crawl_speed", &Tunables::crawl_speed},
    {"snake.pair", "join_time", &Tunables::join_time},
    {"snake.pair", "fall_grace", &Tunables::fall_grace},
    {"snake.pair", "move_time", &Tunables::move_time},
    {"snake.pair", "fly_time", &Tunables::fly_time},
    {"snake.pair", "fly_height", &Tunables::fly_height},
    {"snake.buttons", "combo_window", &Tunables::combo_window},
    {"snake.game", "restart_delay", &Tunables::restart_delay},
    {"snake.game", "move_points", &Tunables::move_points},
    {"snake.game", "speed_bonus", &Tunables::speed_bonus},
    {"snake.game", "obstacle_multiplier", &Tunables::obstacle_multiplier},
    {"snake.game", "attempts", &Tunables::attempts},
    {"snake.game", "call_lead", &Tunables::call_lead},
    {"snake.game", "praise_room", &Tunables::praise_room},
}};

} // namespace

Tunables read_tunables(const KvDocument& config)
{
    return read_knobs<Tunables>(config, "snake.", knobs);
}

void check_config(const KvDocument& config)
{
    read_tunables(config);
}

} // namespace ce::core::snake
