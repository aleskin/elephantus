#include "core/minigames/circus/settings/config.hpp"

#include "core/minigames/common/knobs.hpp"

#include <array>

namespace ce::core::circus
{

namespace
{

constexpr std::array<Knob<Tunables>, 18> knobs = {{
    {"circus.elephant", "walk_speed", &Tunables::walk_speed},
    {"circus.elephant", "jump_height", &Tunables::jump_height},
    {"circus.elephant", "gravity", &Tunables::gravity},
    {"circus.elephant", "fall_grace", &Tunables::fall_grace},
    {"circus.elephant", "rise_time", &Tunables::rise_time},
    {"circus.buttons", "salto_window", &Tunables::salto_window},
    {"circus.game", "restart_delay", &Tunables::restart_delay},
    {"circus.game", "salto_points", &Tunables::salto_points},
    {"circus.game", "speed_bonus", &Tunables::speed_bonus},
    {"circus.game", "backward_slowdown", &Tunables::backward_slowdown},
    {"circus.game", "hoop_multiplier", &Tunables::hoop_multiplier},
    {"circus.game", "perfect_share", &Tunables::perfect_share},
    {"circus.game", "good_share", &Tunables::good_share},
    {"circus.game", "attempts", &Tunables::attempts},
    {"circus.game", "call_lead", &Tunables::call_lead},
    {"circus.game", "praise_room", &Tunables::praise_room},
    {"circus.street", "food_points", &Tunables::food_points},
    {"circus.street", "lane_time", &Tunables::lane_time},
}};

} // namespace

Tunables read_tunables(const KvDocument& config)
{
    return read_knobs<Tunables>(config, "circus.", knobs);
}

void check_config(const KvDocument& config)
{
    read_tunables(config);
}

} // namespace ce::core::circus
