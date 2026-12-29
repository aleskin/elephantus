#include "core/text/lang.hpp"
#include "render/palette.hpp"
#include "render/screens/screens.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <string>

namespace ce::render
{

namespace
{

constexpr Color background_top = palette::menu_top;
constexpr Color background_bottom = palette::menu_bottom;
constexpr Color heading_colour = palette::gold;
constexpr Color text_colour = palette::text;
constexpr Color empty_colour{90, 94, 125, 255};
constexpr Color fresh_box = palette::gold;
constexpr Color fresh_colour = palette::dark_text;
constexpr Color hint_colour = palette::hint;

constexpr int table_width = 560;
constexpr int row_size = 30;
constexpr int row_step = 42;
constexpr float cup_height = 40.0F;
// From the left edge of the table, outside the box of the fresh record.
constexpr float cup_left = 50.0F;

} // namespace

void draw_high_scores(const core::PartyFlow& flow, std::span<const core::RecordEntry> table,
                      std::optional<std::size_t> fresh, ScreenArt& art)
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangleGradientV(0, 0, width, height, background_top, background_bottom);

    draw_text_centred(core::tr("records.title"), 36, 56, heading_colour);
    draw_text_centred(core::tr("minigame." + std::string{flow.records_minigame().id}), 104, 30,
                      hint_colour);

    const int left = (width - table_width) / 2;
    int y = 160;
    for (std::size_t i = 0; i < core::max_records; ++i)
    {
        const std::string place = std::to_string(i + 1) + ".";
        Color colour = text_colour;
        if (fresh && *fresh == i)
        {
            DrawRectangleRounded({static_cast<float>(left - 20), static_cast<float>(y - 6),
                                  static_cast<float>(table_width + 40),
                                  static_cast<float>(row_size + 12)},
                                 0.4F, 8, fresh_box);
            colour = fresh_colour;
        }
        if (i < table.size())
        {
            draw_place_cup(art, i, static_cast<float>(left) - cup_left, static_cast<float>(y - 5),
                           cup_height);
            draw_text(place, left + 50 - measure_text(place, row_size), y, row_size, colour);
            draw_text(table[i].name, left + 90, y, row_size, colour);
            const std::string points = std::to_string(table[i].points);
            draw_text(points, left + table_width - measure_text(points, row_size), y, row_size,
                      colour);
        }
        else
        {
            draw_text(place, left + 50 - measure_text(place, row_size), y, row_size, empty_colour);
            draw_text("—", left + 90, y, row_size, empty_colour);
        }
        y += row_step;
    }

    const std::string hint =
        core::tr(flow.minigames().size() > 1 ? "records.hint_more" : "records.hint");
    draw_text_centred(hint, height - 60, 26, hint_colour);
}

} // namespace ce::render
