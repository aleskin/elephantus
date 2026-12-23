#include "core/text/lang.hpp"
#include "render/screens/menu.hpp"
#include "render/screens/screens.hpp"

#include <string>
#include <vector>

namespace ce::render
{

void draw_settings(const core::PartyFlow& flow, const std::string& language_name)
{
    std::vector<std::string> items;
    for (const core::SettingsItem item : core::settings_items)
    {
        switch (item)
        {
        case core::SettingsItem::Controls:
            items.push_back(core::tr("settings.controls"));
            break;
        case core::SettingsItem::Language:
            items.push_back(core::tr("settings.language", {{"name", language_name}}));
            break;
        }
    }
    draw_menu(core::tr("settings.title"), items, flow.cursor(), core::tr("settings.hint"));
}

} // namespace ce::render
