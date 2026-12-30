#include "app/screen_shots.hpp"

#include "app/save_picture.hpp"
#include "core/input/controls_menu.hpp"
#include "core/party/flow.hpp"
#include "core/party/name_entry.hpp"
#include "core/party/records.hpp"
#include "core/text/lang.hpp"
#include "render/screens/screens.hpp"

#include <raylib.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace ce::app
{

namespace
{

void save(RenderTexture2D target, const std::function<void()>& draw,
          const std::filesystem::path& path)
{
    BeginTextureMode(target);
    draw();
    EndTextureMode();
    save_picture(target, path);
}

} // namespace

void save_screens(std::vector<core::MinigameInfo> minigames, const std::filesystem::path& assets,
                  const std::filesystem::path& dir)
{
    render::ScreenArt art{assets};
    std::filesystem::create_directories(dir);
    core::PartyFlow flow{std::move(minigames)};
    core::MenuInput confirm;
    confirm.confirm = true;

    const RenderTexture2D target = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());
    try
    {
        save(
            target,
            [&art]
            {
                render::draw_title(art, 0.0);
            },
            dir / "title.png");
        flow.input(confirm);
        save(
            target,
            [&]
            {
                render::draw_main_menu(flow, 120, art);
            },
            dir / "main_menu.png");
        flow.input(confirm);
        save(
            target,
            [&]
            {
                render::draw_minigame_list(flow, art);
            },
            dir / "minigame_list.png");
        core::PartyFlow pair = flow;
        core::MenuInput next;
        next.down = true;
        pair.input(next);
        pair.input(next);
        save(
            target,
            [&]
            {
                render::draw_minigame_list(pair, art);
            },
            dir / "minigame_list_pair.png");

        core::PartyFlow settings{
            std::vector<core::MinigameInfo>{flow.minigames().begin(), flow.minigames().end()}};
        core::MenuInput down;
        down.down = true;
        settings.input(confirm);
        settings.input(down);
        settings.input(down);
        settings.input(confirm);
        settings.input(down);
        save(
            target,
            [&]
            {
                render::draw_settings(settings, core::tr("language.name"));
            },
            dir / "settings.png");
        const std::string language = core::language_code();
        const std::filesystem::path lang_dir = assets / "lang";
        core::use_language(core::load_language(lang_dir, core::base_language),
                           core::load_language(lang_dir, core::base_language));
        save(
            target,
            [&]
            {
                render::draw_settings(settings, core::tr("language.name"));
            },
            dir / "settings_en.png");
        core::use_language(core::load_language(lang_dir, language),
                           core::load_language(lang_dir, core::base_language));

        core::ControlsMenu controls{core::default_controls(core::PadLayout::Nintendo),
                                    core::PadLayout::Nintendo};
        const std::string pad_name = "Xtrike Me GP-43";
        save(
            target,
            [&]
            {
                render::draw_controls(controls, core::PadLayout::Nintendo, pad_name);
                render::draw_gamepad_note(core::tr("gamepad.came", {{"name", pad_name}}));
            },
            dir / "controls.png");
        controls.set_gamepad(false);
        save(
            target,
            [&]
            {
                render::draw_controls(controls, core::PadLayout::Nintendo, "");
            },
            dir / "controls_no_gamepad.png");
        controls.set_gamepad(true);
        controls.input(confirm);
        save(
            target,
            [&]
            {
                render::draw_controls(controls, core::PadLayout::Nintendo, pad_name);
            },
            dir / "controls_waiting.png");

        core::NameEntry entry;
        for (const char32_t letter : std::u32string_view{U"POL"})
        {
            entry.type(letter);
        }
        entry.erase();
        save(
            target,
            [&]
            {
                render::draw_name_entry(entry, 420, 0, art, 0.0);
            },
            dir / "name_entry.png");
        entry.type(U'Y');
        core::MenuInput up;
        up.up = true;
        while (entry.picked())
        {
            entry.input(up);
        }
        save(
            target,
            [&]
            {
                render::draw_name_entry(entry, 420, 2, art, 0.0);
            },
            dir / "name_entry_ok.png");

        core::Records records;
        records.add("circus", "PAPA", 420);
        records.add("circus", "POLINA", 380);
        records.add("circus", "POLYA", 150);
        const std::optional<std::size_t> fresh = records.add("circus", "POYA", 400);
        flow.name_entered();
        save(
            target,
            [&]
            {
                render::draw_high_scores(flow, records.table("circus"), fresh, art);
            },
            dir / "high_scores.png");
        save(
            target,
            []
            {
                render::draw_credits(8.0);
            },
            dir / "credits.png");
        save(
            target,
            []
            {
                render::draw_credits(20.0);
            },
            dir / "credits_end.png");

        render::RunResult won{"circus", true, 120, 540, 0};
        save(
            target,
            [&]
            {
                render::draw_result(won, art, 0.2);
            },
            dir / "result_won.png");
        render::RunResult lost{"snake", false, 30, 570};
        save(
            target,
            [&]
            {
                render::draw_result(lost, art, 0.2);
            },
            dir / "result_lost.png");
    }
    catch (...)
    {
        UnloadRenderTexture(target);
        throw;
    }
    UnloadRenderTexture(target);
}

} // namespace ce::app
