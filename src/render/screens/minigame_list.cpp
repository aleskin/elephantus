#include "core/text/lang.hpp"
#include "render/screens/menu.hpp"
#include "render/screens/screens.hpp"

#include <raylib.h>

#include <cstddef>
#include <string>
#include <vector>

namespace ce::render
{

void draw_minigame_list(const core::PartyFlow& flow, ScreenArt& art)
{
    std::vector<std::string> items;
    for (const core::MinigameInfo& info : flow.minigames())
    {
        items.push_back(core::tr("minigame." + std::string{info.id}));
    }
    draw_menu(core::tr("menu.minigames"), items, flow.cursor(), core::tr("menu.hint_list"));
    if (flow.cursor() < flow.minigames().size())
    {
        draw_heroes_beside_list(flow.minigames()[flow.cursor()].id, art);
    }
}

} // namespace ce::render
