#include "render/screens/screens.hpp"

#include <raylib.h>

#include <vector>

namespace ce::render
{

void draw_place_cup(ScreenArt& art, std::size_t place, float middle_x, float top, float height)
{
    const std::vector<Texture2D>& cups = art.cups.textures();
    if (place >= cups.size())
    {
        return;
    }
    const Texture2D& cup = cups[place];
    const float width = height * static_cast<float>(cup.width) / static_cast<float>(cup.height);
    DrawTexturePro(
        cup, Rectangle{0.0F, 0.0F, static_cast<float>(cup.width), static_cast<float>(cup.height)},
        Rectangle{middle_x - width / 2.0F, top, width, height}, Vector2{0.0F, 0.0F}, 0.0F, WHITE);
}

} // namespace ce::render
