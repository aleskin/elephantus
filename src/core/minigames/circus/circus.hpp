#pragma once

#include "core/minigames/circus/game/game.hpp"
#include "core/minigames/common/level_minigame.hpp"
#include "core/party/minigame.hpp"

#include <filesystem>

namespace ce::core::circus
{

// The circus elephant, the first mini-game of Elephantus. One player per run.
extern const MinigameInfo info;

// assets/minigames/circus/levels/campaign.txt
std::filesystem::path campaign_path(const std::filesystem::path& assets);

using CircusMinigame = LevelMinigame<Rules>;

} // namespace ce::core::circus
