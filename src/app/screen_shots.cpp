#include "app/screen_shots.hpp"

#include "core/input/controls_menu.hpp"
#include "core/party/flow.hpp"
#include "core/party/name_entry.hpp"
#include "core/party/records.hpp"
#include "render/screens/screens.hpp"

#include <raylib.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <stdexcept>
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

    Image image = LoadImageFromTexture(target.texture);
    ImageFlipVertical(&image);
    const bool saved = ExportImage(image, path.string().c_str());
    UnloadImage(image);
    if (!saved)
    {
        throw std::runtime_error("cannot save " + path.string());
    }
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
                render::draw_main_menu(flow);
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

        core::ControlsMenu controls{core::default_controls(core::PadLayout::Nintendo),
                                    core::PadLayout::Nintendo};
        const std::string pad_name = "Xtrike Me GP-43";
        save(
            target,
            [&]
            {
                render::draw_controls(controls, core::PadLayout::Nintendo, pad_name);
                render::draw_gamepad_note("Джойстик «" + pad_name +
                                          "» подключён — можно играть на нём");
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
                render::draw_name_entry(entry, 420, 0, 0.0);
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
                render::draw_name_entry(entry, 420, 2, 0.0);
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
                render::draw_high_scores(flow, records.table("circus"), fresh);
            },
            dir / "high_scores.png");
        save(
            target,
            []
            {
                render::draw_credits(8.0);
            },
            dir / "credits.png");
    }
    catch (...)
    {
        UnloadRenderTexture(target);
        throw;
    }
    UnloadRenderTexture(target);
}

} // namespace ce::app
