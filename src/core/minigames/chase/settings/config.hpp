#pragma once

#include "core/minigames/chase/settings/tunables.hpp"
#include "core/text/kv_file.hpp"

namespace ce::core::chase
{

// The [chase.*] sections of the game config; KvError for a wrong one.
Tunables read_tunables(const KvDocument& config);
void check_config(const KvDocument& config);

} // namespace ce::core::chase
