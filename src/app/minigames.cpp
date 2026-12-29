#include "app/minigames.hpp"

#include "core/minigames/chase/chase.hpp"
#include "core/minigames/circus/circus.hpp"
#include "core/minigames/snake/snake.hpp"
#include "core/minigames/street/street.hpp"
#include "render/minigames/chase/chase_play.hpp"
#include "render/minigames/circus/circus_play.hpp"
#include "render/minigames/snake/snake_play.hpp"
#include "render/minigames/street/street_play.hpp"

#include <array>
#include <exception>
#include <iostream>

namespace ce::app
{

namespace
{

const std::array<MinigameModule, 4> modules = {{
    {&core::circus::info, &render::circus::start},
    {&core::street::info, &render::street::start},
    {&core::snake::info, &render::snake::start},
    {&core::chase::info, &render::chase::start},
}};

} // namespace

std::span<const MinigameModule> minigames()
{
    return modules;
}

const MinigameModule* find_minigame(std::string_view id)
{
    for (const MinigameModule& module : modules)
    {
        if (module.info->id == id)
        {
            return &module;
        }
    }
    return nullptr;
}

std::vector<core::MinigameInfo> minigame_infos()
{
    std::vector<core::MinigameInfo> infos;
    for (const MinigameModule& module : modules)
    {
        infos.push_back(*module.info);
    }
    return infos;
}

core::Cast load_game_cast(const std::filesystem::path& assets)
{
    try
    {
        return core::load_cast(assets / "cast.txt");
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: cast: " << error.what() << "\n";
        return {};
    }
}

} // namespace ce::app
