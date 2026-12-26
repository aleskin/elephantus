#pragma once

#include "core/minigames/common/level_minigame.hpp"
#include "core/minigames/snake/game/game.hpp"
#include "core/party/minigame.hpp"

#include <filesystem>

namespace ce::core::snake
{

// The snake and the parrot crawling on together. One player per run.
extern const MinigameInfo info;

// assets/minigames/snake/levels/campaign.txt
std::filesystem::path campaign_path(const std::filesystem::path& assets);

using SnakeMinigame = LevelMinigame<Rules>;

} // namespace ce::core::snake
