#include "core/minigames/chase/settings/config.hpp"

#include "core/minigames/common/knobs.hpp"

#include <array>

namespace ce::core::chase
{

namespace
{

constexpr std::array<Knob<Tunables>, 13> knobs = {{
    {"chase.game", "round_time", &Tunables::round_time},
    {"chase.game", "start_delay", &Tunables::start_delay},
    {"chase.game", "openings", &Tunables::openings},
    {"chase.snake", "lives", &Tunables::lives},
    {"chase.snake", "speed", &Tunables::snake_speed},
    {"chase.snake", "start_length", &Tunables::start_length},
    {"chase.snake", "max_length", &Tunables::max_length},
    {"chase.snake", "growth", &Tunables::growth},
    {"chase.snake", "bump_grace", &Tunables::bump_grace},
    {"chase.snake", "rest_time", &Tunables::rest_time},
    {"chase.parrot", "speed", &Tunables::parrot_speed},
    {"chase.parrot", "fruit_every", &Tunables::fruit_every},
    {"chase.parrot", "max_fruits", &Tunables::max_fruits},
}};

} // namespace

Tunables read_tunables(const KvDocument& config)
{
    return read_knobs<Tunables>(config, "chase.", knobs);
}

void check_config(const KvDocument& config)
{
    read_tunables(config);
}

} // namespace ce::core::chase
