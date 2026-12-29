#pragma once

#include "core/minigames/circus/level/level.hpp"
#include "core/minigames/circus/world/world.hpp"
#include "core/minigames/common/level_game.hpp"
#include "core/party/minigame.hpp"

#include <filesystem>

namespace ce::core::circus
{

// What the shared level run needs to know about the circus.
struct Rules
{
    using World = circus::World;
    using LevelData = circus::LevelData;
    using Tunables = circus::Tunables;
    using Event = circus::Event;
    static constexpr bool endless = false;

    static const MinigameInfo& info();
    static Tunables read_tunables(const KvDocument& config);
    static LevelData load_level(const std::filesystem::path& path);
    // A salto brings points when the elephant lands (owner, 2026-11-28, 2026-11-29).
    // From 1 to 3 more for how exact the jump over a hoop was (owner, 2026-12-29, CEL-00055).
    static int points(const Event& event, const Tunables& tunables);
    static bool finished(const Event& event);
};

using GamePhase = RunPhase;
using Game = LevelGame<Rules>;

} // namespace ce::core::circus
