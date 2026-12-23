#include "core/text/lang.hpp"
#include "render/screens/menu.hpp"
#include "render/screens/screens.hpp"

#include <raylib.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ce::render
{

namespace
{

constexpr float hero_height = 0.36F;

struct Hero
{
    SpriteSet* pictures;
    std::size_t view;
};

// The front views of the heroes of a mini-game; nobody for a game without pictures yet.
std::vector<Hero> heroes_of(std::string_view id, ScreenArt& art)
{
    if (id == "circus")
    {
        return {{&art.elephant, 1}};
    }
    if (id == "snake")
    {
        return {{&art.snake, 3}, {&art.parrot, 2}};
    }
    return {};
}

void draw_heroes(const std::vector<Hero>& heroes)
{
    const float size = static_cast<float>(GetScreenHeight()) * hero_height;
    const float floor = static_cast<float>(GetScreenHeight()) - 110.0F;
    float x = static_cast<float>(GetScreenWidth()) - 40.0F;
    for (auto hero = heroes.rbegin(); hero != heroes.rend(); ++hero)
    {
        const std::vector<Texture2D>& views = hero->pictures->textures();
        if (views.size() <= hero->view)
        {
            continue;
        }
        const Texture2D& picture = views[hero->view];
        const float w = static_cast<float>(picture.width);
        const float h = static_cast<float>(picture.height);
        const float width = size * w / h;
        DrawTexturePro(picture, Rectangle{0.0F, 0.0F, w, h},
                       Rectangle{x - width, floor - size, width, size}, {0.0F, 0.0F}, 0.0F,
                       WHITE);
        x -= width + 10.0F;
    }
}

} // namespace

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
        draw_heroes(heroes_of(flow.minigames()[flow.cursor()].id, art));
    }
}

} // namespace ce::render
