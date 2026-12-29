#pragma once

#include "core/minigames/common/level_game.hpp"
#include "core/minigames/snake/level/level.hpp"
#include "core/minigames/snake/world/world.hpp"
#include "core/party/minigame.hpp"

#include <filesystem>

namespace ce::core::snake
{

// What the shared level run needs to know about the snake and the parrot: levels, attempts
// and points like the elephant's (owner, 2026-12-02).
struct Rules
{
    using World = snake::World;
    using LevelData = snake::LevelData;
    using Tunables = snake::Tunables;
    using Event = snake::Event;
    static constexpr bool endless = false;

    static const MinigameInfo& info();
    static Tunables read_tunables(const KvDocument& config);
    static LevelData load_level(const std::filesystem::path& path);
    static int points(const Event& event, const Tunables& tunables);
    static bool finished(const Event& event);
};

using GamePhase = RunPhase;
using Game = LevelGame<Rules>;

} // namespace ce::core::snake
