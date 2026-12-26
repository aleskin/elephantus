#include "core/text/lang.hpp"
#include "render/palette.hpp"
#include "render/screens/screens.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <string>
#include <string_view>

namespace ce::render
{

namespace
{

constexpr Color background_top = palette::menu_top;
constexpr Color background_bottom = palette::menu_bottom;
constexpr Color heading_colour = palette::gold;
constexpr Color column_colour = palette::hint;
constexpr Color item_colour = palette::item;
constexpr Color cell_colour{50, 56, 90, 255};
constexpr Color chosen_colour = palette::dark_text;
constexpr Color chosen_box = palette::gold;
constexpr Color hint_colour = palette::hint;
constexpr Color shade{0, 0, 0, 170};
constexpr Color dialog_box{40, 46, 80, 255};

constexpr int action_x = 110;
constexpr int keyboard_x = 500;
constexpr int gamepad_x = 840;
constexpr int cell_width = 320;
constexpr int first_row_y = 185;
constexpr int row_step = 62;
constexpr int text_size = 34;
constexpr int cell_height = 52;

// The gamepad name cut to the width of its column.
std::string fit(std::string text, int size)
{
    if (measure_text(text, size) <= cell_width)
    {
        return text;
    }
    while (!text.empty() && measure_text(text + "…", size) > cell_width)
    {
        while (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80)
        {
            text.pop_back();
        }
        if (!text.empty())
        {
            text.pop_back();
        }
    }
    return text + "…";
}

void draw_cell(const std::string& text, int x, int y, bool chosen)
{
    const Rectangle box{static_cast<float>(x), static_cast<float>(y - 10),
                        static_cast<float>(cell_width), static_cast<float>(cell_height)};
    DrawRectangleRounded(box, 0.4F, 8, chosen ? chosen_box : cell_colour);
    const int text_x = x + (cell_width - measure_text(text, text_size)) / 2;
    draw_text(text, text_x, y, text_size, chosen ? chosen_colour : item_colour);
}

void draw_waiting(const core::ControlsMenu& menu)
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangle(0, 0, width, height, shade);
    const int box_width = 860;
    const int box_height = 220;
    const Rectangle box{static_cast<float>((width - box_width) / 2),
                        static_cast<float>((height - box_height) / 2),
                        static_cast<float>(box_width), static_cast<float>(box_height)};
    DrawRectangleRounded(box, 0.2F, 8, dialog_box);
    const std::string action{core::action_name(*menu.button())};
    const bool keyboard = menu.column() == core::ControlsColumn::Keyboard;
    const std::string ask =
        core::tr(keyboard ? "controls.ask_key" : "controls.ask_pad", {{"action", action}});
    const int top = static_cast<int>(box.y);
    draw_text_centred(ask, top + 50, 40, heading_colour);
    draw_text_centred(core::tr(keyboard ? "controls.cancel_key" : "controls.cancel_pad"),
                      top + 130, 30, item_colour);
}

} // namespace

void draw_controls(const core::ControlsMenu& menu, core::PadLayout layout,
                   const std::string& gamepad_name)
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangleGradientV(0, 0, width, height, background_top, background_bottom);

    draw_text_centred(core::tr("controls.title"), 50, 64, heading_colour);
    const int header_y = first_row_y - 55;
    const std::string keyboard_header = core::tr("controls.keyboard");
    draw_text(keyboard_header,
              keyboard_x + (cell_width - measure_text(keyboard_header, 30)) / 2, header_y, 30,
              column_colour);
    const std::string pad_header =
        menu.gamepad() ? fit(gamepad_name, 30) : core::tr("controls.gamepad");
    draw_text(pad_header, gamepad_x + (cell_width - measure_text(pad_header, 30)) / 2, header_y, 30,
              menu.gamepad() ? heading_colour : column_colour);

    const core::Controls& controls = menu.controls();
    int y = first_row_y;
    for (std::size_t row = 0; row < core::controls_menu_rows.size(); ++row)
    {
        const core::GameButton button = core::controls_menu_rows[row];
        const bool chosen_row = menu.row() == row;
        draw_text(core::action_name(button), action_x, y, text_size,
                  chosen_row ? heading_colour : item_colour);
        draw_cell(core::key_label(controls[button].key), keyboard_x, y,
                  chosen_row && menu.column() == core::ControlsColumn::Keyboard);
        if (menu.gamepad())
        {
            draw_cell(core::pad_button_label(controls[button].pad, layout), gamepad_x, y,
                      chosen_row && menu.column() == core::ControlsColumn::Gamepad);
        }
        y += row_step;
    }

    if (!menu.gamepad())
    {
        int line_y = first_row_y + row_step;
        for (const std::string_view key :
             {"controls.no_pad_1", "controls.no_pad_2", "controls.no_pad_3"})
        {
            const std::string line = core::tr(key);
            draw_text(line, gamepad_x + (cell_width - measure_text(line, 28)) / 2, line_y, 28,
                      column_colour);
            line_y += 44;
        }
    }

    y += 10;
    const std::string reset = core::tr("controls.reset");
    const int reset_width = 420;
    if (menu.on_reset())
    {
        const Rectangle box{static_cast<float>((width - reset_width) / 2),
                            static_cast<float>(y - 10), static_cast<float>(reset_width),
                            static_cast<float>(cell_height)};
        DrawRectangleRounded(box, 0.4F, 8, chosen_box);
    }
    draw_text_centred(reset, y, text_size, menu.on_reset() ? chosen_colour : item_colour);

    draw_text_centred(core::tr("controls.hint"), height - 70, 26, hint_colour);

    if (menu.waiting())
    {
        draw_waiting(menu);
    }
}

} // namespace ce::render
