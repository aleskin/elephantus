#include "core/game_info.hpp"
#include "core/text/lang.hpp"
#include "render/palette.hpp"
#include "render/screens/screens.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace ce::render
{

namespace
{

constexpr Color background_top = palette::show_top;
constexpr Color background_bottom = palette::show_bottom;
constexpr Color title_colour = palette::gold;
constexpr Color title_shadow = palette::gold_shadow;
constexpr Color stripe_red{190, 40, 50, 255};
constexpr Color stripe_cream{240, 225, 190, 255};
constexpr Color elephant_grey{160, 160, 170, 255};
constexpr Color elephant_dark{120, 120, 132, 255};
constexpr Color text_colour = palette::text;
constexpr Color band_colour{10, 8, 20, 170};
// The side view of the felt elephant; the picture looks left, the title shows it looking right.
constexpr std::size_t elephant_side = 0;
constexpr float elephant_height = 0.46F;

// Circus tent stripes along the top edge.
void draw_tent(int width)
{
    const int stripe = 80;
    for (int x = 0, i = 0; x < width; x += stripe, ++i)
    {
        const Color colour = i % 2 == 0 ? stripe_red : stripe_cream;
        DrawTriangle({static_cast<float>(x), 0.0F}, {static_cast<float>(x) + stripe / 2.0F, 70.0F},
                     {static_cast<float>(x + stripe), 0.0F}, colour);
    }
}

// The picture fills the screen; a darker copy of it covers the sides.
void draw_backdrop(const Texture2D& picture, int width, int height)
{
    const float w = static_cast<float>(picture.width);
    const float h = static_cast<float>(picture.height);
    const Rectangle source{0.0F, 0.0F, w, h};
    const float cover = std::max(width / w, height / h);
    const Rectangle wide{(width - w * cover) / 2.0F, (height - h * cover) / 2.0F, w * cover,
                         h * cover};
    DrawTexturePro(picture, source, wide, {0.0F, 0.0F}, 0.0F, Color{120, 110, 140, 255});
    const float fit = std::min(width / w, height / h);
    const Rectangle whole{(width - w * fit) / 2.0F, (height - h * fit) / 2.0F, w * fit, h * fit};
    DrawTexturePro(picture, source, whole, {0.0F, 0.0F}, 0.0F, WHITE);
}

void draw_felt_elephant(const Texture2D& picture, float x, float floor, float size)
{
    const float w = static_cast<float>(picture.width);
    const float h = static_cast<float>(picture.height);
    const float width = size * w / h;
    DrawEllipse(static_cast<int>(x), static_cast<int>(floor), width * 0.45F, size * 0.05F,
                Fade(BLACK, 0.4F));
    DrawTexturePro(picture, Rectangle{0.0F, 0.0F, -w, h},
                   Rectangle{x - width / 2.0F, floor - size, width, size}, {0.0F, 0.0F}, 0.0F,
                   WHITE);
}

// A grey elephant from circles, looking right, standing at (x, floor).
void draw_elephant(float x, float floor, float bob)
{
    const float y = floor - 110.0F + bob;
    for (const float leg : {-60.0F, -25.0F, 25.0F, 60.0F})
    {
        DrawRectangleRounded({x + leg - 16.0F, y + 20.0F, 32.0F, floor - y - 20.0F}, 0.4F, 6,
                             elephant_dark);
    }
    DrawEllipse(static_cast<int>(x), static_cast<int>(y), 100.0F, 70.0F, elephant_grey);
    DrawCircleV({x + 105.0F, y - 40.0F}, 55.0F, elephant_grey);
    DrawEllipse(static_cast<int>(x + 75.0F), static_cast<int>(y - 35.0F), 35.0F, 50.0F,
                elephant_dark);
    DrawLineEx({x + 145.0F, y - 25.0F}, {x + 175.0F, y + 25.0F}, 26.0F, elephant_grey);
    DrawLineEx({x + 175.0F, y + 25.0F}, {x + 200.0F, y + 10.0F}, 20.0F, elephant_grey);
    DrawCircleV({x + 125.0F, y - 55.0F}, 7.0F, BLACK);
    DrawLineEx({x - 98.0F, y - 5.0F}, {x - 125.0F, y + 35.0F}, 6.0F, elephant_dark);
}

} // namespace

void draw_title(ScreenArt& art, double time)
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    const std::vector<Texture2D>& tent = art.tent.textures();
    const std::vector<Texture2D>& elephant = art.elephant.textures();
    if (tent.empty())
    {
        DrawRectangleGradientV(0, 0, width, height, background_top, background_bottom);
        draw_tent(width);
    }
    else
    {
        draw_backdrop(tent.front(), width, height);
    }

    const std::string name{core::game_title()};
    const int size = 120;
    const int x = (width - measure_text(name, size)) / 2;
    draw_text(name, x + 6, 106, size, title_shadow);
    draw_text(name, x, 100, size, title_colour);

    const float floor = static_cast<float>(height) - 150.0F;
    const float bob = 6.0F * static_cast<float>(std::sin(time * 3.0));
    if (elephant.size() > elephant_side)
    {
        draw_felt_elephant(elephant[elephant_side], static_cast<float>(width) * 0.2F,
                           floor + bob, static_cast<float>(height) * elephant_height);
    }
    else
    {
        DrawEllipse(width / 2, static_cast<int>(floor), 190.0F, 18.0F, Fade(BLACK, 0.4F));
        draw_elephant(static_cast<float>(width) / 2.0F - 40.0F, floor, bob);
    }

    DrawRectangle(0, height - 150, width, 150, band_colour);
    if (std::fmod(time, 1.0) < 0.65)
    {
        draw_text_centred(core::tr("title.press"), height - 110, 52, text_colour);
    }
    const std::string version = "v" + std::string{core::game_version()};
    draw_text(version, width - measure_text(version, 22) - 16, height - 36, 22,
              Fade(text_colour, 0.5F));
}

} // namespace ce::render
