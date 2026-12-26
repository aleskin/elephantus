#include "app/player_files.hpp"

#include "core/settings/user_files.hpp"
#include "core/text/kv_file.hpp"
#include "core/text/lang.hpp"

#include <cstddef>
#include <exception>
#include <iostream>
#include <vector>

namespace ce::app
{

namespace fs = std::filesystem;

namespace
{

void save_language(const std::string& code)
{
    const fs::path dir = core::user_config_dir();
    if (dir.empty())
    {
        return;
    }
    try
    {
        core::write_text_file(dir / "settings.txt",
                              "# Elephantus: what was chosen in \"Settings\".\n\n"
                              "[game]\nlanguage = " +
                                  code + "\n");
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: settings: " << error.what() << "\n";
    }
}

std::optional<fs::path> records_path()
{
    const fs::path dir = core::user_data_dir();
    if (dir.empty())
    {
        return std::nullopt;
    }
    return dir / "records.txt";
}

std::optional<fs::path> progress_path()
{
    const fs::path dir = core::user_data_dir();
    if (dir.empty())
    {
        return std::nullopt;
    }
    return dir / "save.txt";
}

} // namespace

std::optional<core::Controls> load_saved_controls(core::PadLayout layout)
{
    const fs::path dir = core::user_config_dir();
    if (dir.empty())
    {
        return std::nullopt;
    }
    try
    {
        return core::load_controls(dir / "controls.txt", layout);
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: controls: " << error.what() << "; using the defaults\n";
        return std::nullopt;
    }
}

void save_controls(const core::Controls& controls)
{
    const fs::path dir = core::user_config_dir();
    if (dir.empty())
    {
        return;
    }
    try
    {
        core::write_text_file(dir / "controls.txt", core::format_controls(controls));
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: controls: " << error.what() << "\n";
    }
}

std::string saved_language()
{
    const fs::path dir = core::user_config_dir();
    if (dir.empty() || !fs::exists(dir / "settings.txt"))
    {
        return {};
    }
    try
    {
        const core::KvDocument document = core::load_kv_file(dir / "settings.txt");
        const core::KvSection* game = document.first("game");
        return game == nullptr ? std::string{} : game->text("language", "");
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: settings: " << error.what() << "\n";
        return {};
    }
}

void set_language(const fs::path& assets, const std::string& code)
{
    const fs::path dir = assets / "lang";
    const core::Language english = core::load_language(dir, core::base_language);
    if (code != core::base_language)
    {
        try
        {
            core::use_language(core::load_language(dir, code), english);
            return;
        }
        catch (const std::exception& error)
        {
            std::cerr << "circus_elephant: language: " << error.what() << "; using English\n";
        }
    }
    core::use_language(english, english);
}

void step_language(const fs::path& assets, int step)
{
    const std::vector<core::LanguageInfo> languages = core::list_languages(assets / "lang");
    if (languages.empty())
    {
        return;
    }
    const auto count = static_cast<int>(languages.size());
    int index = 0;
    for (int i = 0; i < count; ++i)
    {
        if (languages[static_cast<std::size_t>(i)].code == core::language_code())
        {
            index = i;
        }
    }
    index = ((index + step) % count + count) % count;
    const std::string& code = languages[static_cast<std::size_t>(index)].code;
    set_language(assets, code);
    save_language(code);
}

core::Records load_saved_records()
{
    const std::optional<fs::path> path = records_path();
    if (!path)
    {
        return {};
    }
    try
    {
        return core::load_records(*path);
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: records: " << error.what() << "; starting with none\n";
        core::put_aside(*path);
        return {};
    }
}

void save_records(const core::Records& records)
{
    const std::optional<fs::path> path = records_path();
    if (!path)
    {
        return;
    }
    try
    {
        core::write_text_file(*path, core::format_records(records));
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: records: " << error.what() << "\n";
    }
}

core::Progress load_saved_progress(std::string& note)
{
    const std::optional<fs::path> path = progress_path();
    if (!path)
    {
        return {};
    }
    try
    {
        return core::load_progress(*path);
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: save: " << error.what() << "; starting over\n";
        core::put_aside(*path);
        note = core::tr("progress.broken");
        return {};
    }
}

void save_progress(const core::Progress& progress)
{
    const std::optional<fs::path> path = progress_path();
    if (!path)
    {
        return;
    }
    try
    {
        core::write_text_file(*path, core::format_progress(progress));
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: save: " << error.what() << "\n";
    }
}

} // namespace ce::app
