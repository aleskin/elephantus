#include "core/text/lang.hpp"
#include "render/palette.hpp"
#include "render/screens/screens.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <cmath>
#include <optional>
#include <string>

namespace ce::render
{

namespace
{

constexpr Color background_top = palette::menu_top;
constexpr Color background_bottom = palette::menu_bottom;
constexpr Color heading_colour = palette::gold;
constexpr Color text_colour = palette::text;
constexpr Color box_colour{44, 48, 80, 255};
constexpr Color empty_colour{70, 74, 105, 255};
constexpr Color chosen_colour = palette::gold;
constexpr Color dark_colour = palette::dark_text;
constexpr Color hint_colour = palette::hint;

constexpr int box_width = 90;
constexpr int box_height = 110;
constexpr int box_gap = 20;
constexpr int ok_width = 150;
constexpr int ok_gap = 40;
constexpr int letter_size = 72;
constexpr float cup_height = 130.0F;
constexpr float cup_top = 40.0F;
constexpr float cup_beside = 100.0F;

void draw_centred_in(const std::string& text, Rectangle box, int size, Color colour)
{
    const int x =
        static_cast<int>(box.x) + (static_cast<int>(box.width) - measure_text(text, size)) / 2;
    const int y = static_cast<int>(box.y) + (static_cast<int>(box.height) - size) / 2;
    draw_text(text, x, y, size, colour);
}

void draw_arrows(Rectangle box, Color colour)
{
    const float middle = box.x + box.width / 2.0F;
    const float top = box.y - 14.0F;
    const float bottom = box.y + box.height + 14.0F;
    DrawTriangle({middle, top - 18.0F}, {middle - 16.0F, top}, {middle + 16.0F, top}, colour);
    DrawTriangle({middle, bottom + 18.0F}, {middle + 16.0F, bottom}, {middle - 16.0F, bottom},
                 colour);
}

} // namespace

void draw_name_entry(const core::NameEntry& entry, int points, std::size_t place, ScreenArt& art,
                     double time)
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangleGradientV(0, 0, width, height, background_top, background_bottom);

    const std::string heading = place == 0
                                    ? core::tr("name.new_record")
                                    : core::tr("name.place", {{"n", std::to_string(place + 1)}});
    draw_text_centred(heading, 60, 64, heading_colour);
    const float beside = static_cast<float>(measure_text(heading, 64)) / 2.0F + cup_beside;
    draw_place_cup(art, place, static_cast<float>(width) / 2.0F - beside, cup_top, cup_height);
    draw_place_cup(art, place, static_cast<float>(width) / 2.0F + beside, cup_top, cup_height);
    draw_text_centred(core::tr("name.points", {{"n", std::to_string(points)}}), 150, 44,
                      text_colour);
    draw_text_centred(core::tr("name.write", {{"min", std::to_string(core::min_name_letters)},
                                              {"max", std::to_string(core::max_name_letters)}}),
                      215, 30, hint_colour);

    const auto slots = static_cast<int>(core::max_name_letters);
    const int total = slots * box_width + (slots - 1) * box_gap + ok_gap + ok_width;
    const int left = (width - total) / 2;
    const int top = 320;
    const std::u32string& letters = entry.letters();
    const std::optional<char32_t> picked = entry.picked();
    const bool blink_on = std::fmod(time, 0.8) < 0.5;

    for (int i = 0; i < slots; ++i)
    {
        const Rectangle box{static_cast<float>(left + i * (box_width + box_gap)),
                            static_cast<float>(top), static_cast<float>(box_width),
                            static_cast<float>(box_height)};
        const auto index = static_cast<std::size_t>(i);
        if (index < letters.size())
        {
            DrawRectangleRounded(box, 0.2F, 8, box_colour);
            draw_centred_in(core::to_utf8(letters.substr(index, 1)), box, letter_size, text_colour);
        }
        else if (index == letters.size() && picked)
        {
            DrawRectangleRounded(box, 0.2F, 8, box_colour);
            DrawRectangleRoundedLinesEx(box, 0.2F, 8, 4.0F, chosen_colour);
            if (blink_on)
            {
                draw_centred_in(core::to_utf8(std::u32string(1, *picked)), box, letter_size,
                                chosen_colour);
            }
            draw_arrows(box, chosen_colour);
        }
        else
        {
            DrawRectangleRounded(box, 0.2F, 8, Fade(box_colour, 0.5F));
            DrawRectangle(static_cast<int>(box.x) + 18, top + box_height - 24, box_width - 36, 6,
                          empty_colour);
        }
    }

    const Rectangle ok{static_cast<float>(left + slots * (box_width + box_gap) - box_gap + ok_gap),
                       static_cast<float>(top), static_cast<float>(ok_width),
                       static_cast<float>(box_height)};
    const std::string ok_text = core::tr("name.ok");
    if (!picked)
    {
        DrawRectangleRounded(ok, 0.3F, 8, chosen_colour);
        draw_centred_in(ok_text, ok, 56, dark_colour);
        draw_arrows(ok, chosen_colour);
    }
    else if (letters.size() >= core::min_name_letters)
    {
        DrawRectangleRoundedLinesEx(ok, 0.3F, 8, 4.0F, chosen_colour);
        draw_centred_in(ok_text, ok, 56, chosen_colour);
    }
    else
    {
        DrawRectangleRoundedLinesEx(ok, 0.3F, 8, 3.0F, empty_colour);
        draw_centred_in(ok_text, ok, 56, empty_colour);
    }

    draw_text_centred(core::tr("name.hint_letters"), height - 110, 26, hint_colour);
    draw_text_centred(core::tr("name.hint_keyboard"), height - 70, 26, hint_colour);
}

} // namespace ce::render
