#include "app/options.hpp"

#include <raylib.h>

#include <stdexcept>
#include <string_view>

namespace ce::app
{

namespace fs = std::filesystem;

Options parse_options(int argc, char** argv)
{
    Options options;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view name{argv[i]};
        if (i + 1 >= argc)
        {
            throw std::invalid_argument("missing value after " + std::string{name});
        }
        const fs::path value{argv[++i]};
        if (name == "--assets")
        {
            options.assets = value;
        }
        else if (name == "--lang")
        {
            options.lang = value.string();
        }
        else if (name == "--minigame")
        {
            options.minigame = value.string();
        }
        else if (name == "--script")
        {
            options.script = value;
        }
        else if (name == "--shots")
        {
            options.shots = value;
        }
        else if (name == "--level")
        {
            options.level = std::stoi(value.string());
            if (options.level < 1)
            {
                throw std::invalid_argument("--level starts at 1");
            }
        }
        else if (name == "--perf")
        {
            options.perf = value;
        }
        else if (name == "--perf-budget")
        {
            options.perf_budget = std::stod(value.string());
        }
        else if (name == "--screens")
        {
            options.screens = value;
        }
        else
        {
            throw std::invalid_argument("unknown option " + std::string{name});
        }
    }
    return options;
}

fs::path find_assets(const Options& options)
{
    if (options.assets)
    {
        return *options.assets;
    }
    if (fs::is_directory("assets"))
    {
        return "assets";
    }
    const fs::path exe_dir{GetApplicationDirectory()};
    if (fs::is_directory(exe_dir / "assets"))
    {
        return exe_dir / "assets";
    }
    return exe_dir / ".." / "assets";
}

} // namespace ce::app
