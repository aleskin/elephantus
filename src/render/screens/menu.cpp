#include "render/screens/menu.hpp"

#include "render/palette.hpp"
#include "render/screens/screens.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <cstddef>
#include <string_view>
#include <vector>

namespace ce::render
{

namespace
{

constexpr Color background_top = palette::menu_top;
constexpr Color background_bottom = palette::menu_bottom;
constexpr Color heading_colour = palette::gold;
constexpr Color item_colour = palette::item;
constexpr Color chosen_colour = palette::dark_text;
constexpr Color chosen_box = palette::gold;
constexpr Color hint_colour = palette::hint;
constexpr Color note_box{40, 46, 80, 235};

struct Hero
{
    SpriteSet* pictures;
    std::size_t view;
};

// The front views of the heroes of a mini-game; nobody for a game without pictures yet.
std::vector<Hero> heroes_of(std::string_view id, ScreenArt& art)
{
    if (id == "circus" || id == "street")
    {
        return {{&art.elephant, 1}};
    }
    if (id == "snake" || id == "chase")
    {
        return {{&art.snake, 3}, {&art.parrot, 2}};
    }
    return {};
}

void draw_heroes(const std::vector<Hero>& heroes, float height_share)
{
    const float size = static_cast<float>(GetScreenHeight()) * height_share;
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

void draw_minigame_heroes(std::string_view id, ScreenArt& art, float height_share)
{
    draw_heroes(heroes_of(id, art), height_share);
}

void draw_gamepad_note(const std::string& note)
{
    if (note.empty())
    {
        return;
    }
    const int size = 30;
    const int padding = 24;
    const int width = measure_text(note, size) + 2 * padding;
    const int height = size + padding;
    const Rectangle box{static_cast<float>((GetScreenWidth() - width) / 2),
                        static_cast<float>(GetScreenHeight() - height - 40),
                        static_cast<float>(width), static_cast<float>(height)};
    DrawRectangleRounded(box, 0.4F, 8, note_box);
    draw_text_centred(note, static_cast<int>(box.y) + padding / 2, size, heading_colour);
}

void draw_menu(const std::string& heading, const std::vector<std::string>& items,
               std::size_t cursor, const std::string& hint)
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangleGradientV(0, 0, width, height, background_top, background_bottom);

    draw_text_centred(heading, 80, 64, heading_colour);

    const int item_size = 44;
    const int item_step = 80;
    const int box_width = 560;
    int y = 230;
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        if (i == cursor)
        {
            const Rectangle box{static_cast<float>((width - box_width) / 2),
                                static_cast<float>(y - 14), static_cast<float>(box_width),
                                static_cast<float>(item_size + 28)};
            DrawRectangleRounded(box, 0.4F, 8, chosen_box);
            draw_text_centred(items[i], y, item_size, chosen_colour);
        }
        else
        {
            draw_text_centred(items[i], y, item_size, item_colour);
        }
        y += item_step;
    }

    draw_text_centred(hint, height - 70, 26, hint_colour);
}

} // namespace ce::render
