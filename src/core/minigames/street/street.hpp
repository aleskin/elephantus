#pragma once

#include "core/minigames/circus/game/game.hpp"
#include "core/minigames/common/level_minigame.hpp"
#include "core/party/minigame.hpp"

#include <filesystem>

namespace ce::core::street
{

// The elephant on the street (owner, 2026-12-29, CEL-00174): a mini-game of its own with levels,
// points and records of its own. The elephant, his jumps and the mice are the ones of the circus:
// its World plays every level whose location is the street.
extern const MinigameInfo info;

struct Rules : circus::Rules
{
    // Owner (2026-12-29): nobody loses on the street; without hearts the fight starts over.
    static constexpr bool endless = true;

    static const MinigameInfo& info();
    // The elephant from the [circus.*] sections, the street itself from [street.game].
    static Tunables read_tunables(const KvDocument& config);
    // Throws KvError for a level that is not on the street.
    static LevelData load_level(const std::filesystem::path& path);
};

// assets/minigames/street/levels/campaign.txt
std::filesystem::path campaign_path(const std::filesystem::path& assets);

using StreetMinigame = LevelMinigame<Rules>;

} // namespace ce::core::street
