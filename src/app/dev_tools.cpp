#include "app/dev_tools.hpp"

#include "core/text/lang.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace ce::app
{

bool dev_tools()
{
#ifdef CE_DEV_TOOLS
    return true;
#else
    return false;
#endif
}

void dev_level_keys(core::Minigame& game)
{
    if (!dev_tools())
    {
        return;
    }
    const int levels = std::min(game.level_count(), 9);
    for (int i = 0; i < levels; ++i)
    {
        if (IsKeyPressed(KEY_ONE + i))
        {
            game.go_to_level(i);
            return;
        }
    }
    if (IsKeyPressed(KEY_R))
    {
        game.go_to_level(game.level());
    }
}

void draw_dev_strip(const core::Minigame* game, int window_width, const core::FrameMeter& frames)
{
    if (!dev_tools())
    {
        return;
    }
    std::string text = "DEV";
    if (game != nullptr)
    {
        const int levels = std::min(game->level_count(), 9);
        text += "   1";
        if (levels > 1)
        {
            text += "-" + std::to_string(levels);
        }
        text += ": " + core::tr("dev.levels");
    }
    if (frames.fps() > 0)
    {
        const int worst_ms = static_cast<int>(std::lround(frames.worst() * 1000.0));
        text += "   " + core::tr("dev.frames", {{"fps", std::to_string(frames.fps())},
                                                {"ms", std::to_string(worst_ms)}});
    }
    const int size = 18;
    const int width = render::measure_text(text, size) + 16;
    const int x = window_width - width - 12;
    const int y = 56;
    DrawRectangle(x, y, width, size + 8, Fade(MAROON, 0.85F));
    render::draw_text(text, x + 8, y + 4, size, RAYWHITE);
}

} // namespace ce::app
