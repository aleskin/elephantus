#include "core/text/lang.hpp"
#include "render/palette.hpp"
#include "render/screens/menu.hpp"
#include "render/screens/screens.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <string>
#include <vector>

namespace ce::render
{

namespace
{

std::string label(core::MainMenuItem item)
{
    switch (item)
    {
    case core::MainMenuItem::Minigames:
        return core::tr("menu.minigames");
    case core::MainMenuItem::Records:
        return core::tr("menu.records");
    case core::MainMenuItem::Settings:
        return core::tr("menu.settings");
    case core::MainMenuItem::Credits:
        return core::tr("menu.credits");
    case core::MainMenuItem::Quit:
        return core::tr("menu.quit");
    }
    return "?";
}

} // namespace

void draw_main_menu(const core::PartyFlow& flow, int points, ScreenArt& art)
{
    std::vector<std::string> items;
    for (const core::MainMenuItem item : core::main_menu_items)
    {
        items.push_back(label(item));
    }
    draw_menu("Elephantus", items, flow.cursor(), core::tr("menu.hint_main"));
    draw_text_centred(core::tr("menu.points", {{"n", std::to_string(points)}}), 160, 30,
                      palette::hint);
    draw_friends(art, static_cast<float>(GetScreenHeight()) - 110.0F);
}

} // namespace ce::render
