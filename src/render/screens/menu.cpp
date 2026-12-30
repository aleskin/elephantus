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
constexpr int menu_box_width = 560;
// The heroes beside a menu: their feet above the bottom of the screen, the room to its edge.
constexpr float heroes_floor = 110.0F;
constexpr float heroes_margin = 40.0F;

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

const Texture2D* picture_of(const Hero& hero)
{
    const std::vector<Texture2D>& views = hero.pictures->textures();
    return hero.view < views.size() ? &views[hero.view] : nullptr;
}

float width_at(const Texture2D& picture, float height)
{
    return height * static_cast<float>(picture.width) / static_cast<float>(picture.height);
}

// The picture on the floor, its left edge at `left`.
void draw_standing(const Texture2D& picture, float left, float floor, float height)
{
    const Rectangle whole{0.0F, 0.0F, static_cast<float>(picture.width),
                          static_cast<float>(picture.height)};
    DrawTexturePro(picture, whole,
                   Rectangle{left, floor - height, width_at(picture, height), height}, {0.0F, 0.0F},
                   0.0F, WHITE);
}

// In a row that ends at the right edge of the screen.
void draw_on_the_right(const std::vector<Hero>& heroes, float floor, float height, float margin)
{
    float x = static_cast<float>(GetScreenWidth()) - margin;
    for (auto hero = heroes.rbegin(); hero != heroes.rend(); ++hero)
    {
        if (const Texture2D* picture = picture_of(*hero))
        {
            x -= width_at(*picture, height);
            draw_standing(*picture, x, floor, height);
            x -= 10.0F;
        }
    }
}

} // namespace

void draw_minigame_heroes(std::string_view id, ScreenArt& art, float height_share)
{
    const float screen = static_cast<float>(GetScreenHeight());
    draw_on_the_right(heroes_of(id, art), screen - heroes_floor, screen * height_share,
                      heroes_margin);
}

void draw_heroes_beside_list(std::string_view id, ScreenArt& art)
{
    const std::vector<Hero> heroes = heroes_of(id, art);
    if (heroes.size() != 2)
    {
        draw_minigame_heroes(id, art);
        return;
    }
    const float screen = static_cast<float>(GetScreenHeight());
    const float width = static_cast<float>(GetScreenWidth());
    const float height = screen * 0.36F;
    // The middle of the room between the edge of the screen and the box of the chosen line.
    const float side = (width - static_cast<float>(menu_box_width)) / 4.0F;
    for (std::size_t i = 0; i < heroes.size(); ++i)
    {
        if (const Texture2D* picture = picture_of(heroes[i]))
        {
            const float middle = i == 0 ? side : width - side;
            draw_standing(*picture, middle - width_at(*picture, height) / 2.0F,
                          screen - heroes_floor, height);
        }
    }
}

bool draw_friends(ScreenArt& art, float floor)
{
    const float screen = static_cast<float>(GetScreenHeight());
    draw_on_the_right(heroes_of("snake", art), floor, screen * 0.31F, 20.0F);
    const Texture2D* elephant = picture_of({&art.waving_elephant, 0});
    if (elephant == nullptr)
    {
        return false;
    }
    draw_standing(*elephant, heroes_margin, floor, screen * 0.46F);
    return true;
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
    int y = 230;
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        if (i == cursor)
        {
            const Rectangle box{static_cast<float>((width - menu_box_width) / 2),
                                static_cast<float>(y - 14), static_cast<float>(menu_box_width),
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
