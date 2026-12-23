#include "render/minigames/common/hud_parts.hpp"

#include "core/text/lang.hpp"
#include "render/text.hpp"

#include <algorithm>
#include <utility>

namespace ce::render::hud
{

int draw_button(const std::string& label, int x, int y)
{
    const int size = 24;
    const int height = 36;
    const int width = std::max(height, measure_text(label, size) + 20);
    DrawRectangleRounded({static_cast<float>(x), static_cast<float>(y), static_cast<float>(width),
                          static_cast<float>(height)},
                         0.5F, 8, button_colour);
    draw_text(label, x + (width - measure_text(label, size)) / 2, y + height / 2 - size / 2 - 1,
              size, BLACK);
    return x + width + 8;
}

int draw_words(std::string_view words, int x, int y)
{
    const int size = 24;
    draw_text(words, x, y + 4, size, text_colour);
    return x + measure_text(words, size) + 10;
}

void draw_big_centred(std::string_view text, int y, Color colour)
{
    const int size = 64;
    const int width = measure_text(text, size);
    const int x = (GetScreenWidth() - width) / 2;
    DrawRectangleRounded({static_cast<float>(x - 30), static_cast<float>(y - 16),
                          static_cast<float>(width + 60), static_cast<float>(size + 32)},
                         0.3F, 8, panel);
    draw_text(text, x, y, size, colour);
}

void draw_small_centred(std::string_view text, int y)
{
    const int size = 32;
    const int width = measure_text(text, size);
    const int x = (GetScreenWidth() - width) / 2;
    DrawRectangleRounded({static_cast<float>(x - 20), static_cast<float>(y - 10),
                          static_cast<float>(width + 40), static_cast<float>(size + 20)},
                         0.3F, 8, panel);
    draw_text(text, x, y, size, text_colour);
}

const std::string& label_of(const core::ButtonLabels& labels, core::GameButton button)
{
    return labels[static_cast<std::size_t>(button)];
}

std::string record_text(int record, std::string_view holder)
{
    std::string text = core::tr("hud.record", {{"n", std::to_string(record)}});
    if (!holder.empty())
    {
        text += " ";
        text += holder;
    }
    return text;
}

void draw_status(const RunView& run, std::string_view holder)
{
    const std::string level = core::tr("hud.level", {{"n", std::to_string(run.level_index + 1)},
                                                     {"count", std::to_string(run.level_count)}});
    const std::string level_score =
        core::tr("hud.level_points", {{"n", std::to_string(run.level_score)}});
    const std::string score = core::tr("hud.total", {{"n", std::to_string(run.score)}});
    const std::string attempt =
        core::tr("hud.attempt", {{"n", std::to_string(run.attempt)},
                                 {"count", std::to_string(run.attempt_count)}});
    const std::string record = record_text(run.record, holder);
    const int size = 28;
    const int gap = 36;
    int x = 26;
    const int width = measure_text(level, size) + measure_text(level_score, size) +
                      measure_text(score, size) + measure_text(attempt, size) +
                      measure_text(record, size) + 4 * gap;
    DrawRectangleRounded({12.0F, 12.0F, static_cast<float>(width + 28), 46.0F}, 0.4F, 8, panel);
    draw_text(level, x, 20, size, text_colour);
    x += measure_text(level, size) + gap;
    draw_text(level_score, x, 20, size, button_colour);
    x += measure_text(level_score, size) + gap;
    draw_text(score, x, 20, size, button_colour);
    x += measure_text(score, size) + gap;
    draw_text(attempt, x, 20, size, text_colour);
    x += measure_text(attempt, size) + gap;
    draw_text(record, x, 20, size, good_colour);
}

void draw_leave_hint()
{
    const std::string leave = core::tr("hud.leave");
    draw_text(leave, GetScreenWidth() - measure_text(leave, 22) - 20, 22, 22,
              Fade(text_colour, 0.7F));
}

int draw_hint_bar()
{
    const int y = GetScreenHeight() - 64;
    DrawRectangle(0, y - 12, GetScreenWidth(), 64, panel);
    return y;
}

void draw_gains(std::span<const core::PointsGain> gains, Vector2 from)
{
    const int size = 52;
    const float rise = 110.0F;
    for (const core::PointsGain& gain : gains)
    {
        const float t = static_cast<float>(gain.age / core::points_gain_time);
        // Pops in big, then floats up and fades over the last half.
        const float pop = t < 0.15F ? 0.6F + 0.4F * t / 0.15F : 1.0F;
        const float alpha = t < 0.5F ? 1.0F : 1.0F - (t - 0.5F) / 0.5F;
        const int shown_size = static_cast<int>(static_cast<float>(size) * pop);
        const std::string text = "+" + std::to_string(gain.points);
        const int x = static_cast<int>(from.x) - measure_text(text, shown_size) / 2;
        const int y = static_cast<int>(from.y - rise * t) - shown_size;
        // A dark outline, so it reads over the spectators' faces.
        const Color outline = Fade(Color{70, 30, 20, 255}, alpha);
        for (const auto& [dx, dy] : {std::pair{-3, 0}, {3, 0}, {0, -3}, {0, 3}, {3, 3}})
        {
            draw_text(text, x + dx, y + dy, shown_size, outline);
        }
        draw_text(text, x, y, shown_size, Fade(button_colour, alpha));
    }
}

bool draw_run_message(const RunView& run, const core::ButtonLabels& labels, std::string_view holder)
{
    switch (run.phase)
    {
    case core::RunPhase::Playing:
        return false;
    case core::RunPhase::LevelFailed:
        draw_big_centred(core::tr(run.attempts_left > 0 ? "hud.oops_again" : "hud.oops"), 150,
                         bad_colour);
        draw_small_centred(
            core::tr("hud.attempts_left", {{"n", std::to_string(run.attempts_left)}}), 250);
        if (run.level_score > 0)
        {
            draw_small_centred(
                core::tr("hud.level_lost", {{"n", std::to_string(run.level_score)}}), 320);
        }
        return true;
    case core::RunPhase::LevelComplete:
        draw_big_centred(core::tr("hud.level_won", {{"n", std::to_string(run.level_score)}}), 150,
                         good_colour);
        draw_small_centred(core::tr("hud.total_press",
                                    {{"n", std::to_string(run.score)},
                                     {"button", label_of(labels, core::GameButton::A)}}),
                           250);
        return true;
    case core::RunPhase::CampaignComplete:
    case core::RunPhase::GameOver:
    case core::RunPhase::Done:
    {
        const bool won = run.phase != core::RunPhase::GameOver;
        const std::string title = core::tr(won ? "hud.all_levels" : "hud.no_attempts",
                                           {{"n", std::to_string(run.best)}});
        draw_big_centred(title, 150, won ? good_colour : button_colour);
        draw_small_centred(core::tr("hud.record_press",
                                    {{"record", record_text(run.record, holder)},
                                     {"button", label_of(labels, core::GameButton::A)}}),
                           250);
        return true;
    }
    }
    return false;
}

} // namespace ce::render::hud
