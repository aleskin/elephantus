#pragma once

#include "core/minigames/snake/settings/tunables.hpp"
#include "core/text/kv_file.hpp"

namespace ce::core::snake
{

// The snake and parrot numbers in the game config: [snake.pair], [snake.buttons],
// [snake.game]. A missing key keeps the value from the code; an unknown [snake.…] section
// or key is an error, and every number must be above zero.
Tunables read_tunables(const KvDocument& config);

// MinigameInfo::check_config for the snake and the parrot.
void check_config(const KvDocument& config);

} // namespace ce::core::snake
