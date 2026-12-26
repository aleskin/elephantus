#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace ce::app
{

// circus_elephant [--assets DIR] [--lang CODE] [--level N]
//                 [--minigame ID --script FILE [--shots DIR]]
//                 [--minigame ID --perf FILE [--perf-budget MS]] [--screens DIR]
// Without --script, --perf or --screens: the title, the menus and the mini-games.
struct Options
{
    std::optional<std::filesystem::path> assets;
    // The language of the texts, assets/lang/<CODE>.txt; otherwise the one chosen in the
    // settings, otherwise the computer's. Scripts and shots are Russian unless told.
    std::optional<std::string> lang;
    // The mini-game a script plays and --level is for.
    std::string minigame = "circus";
    std::optional<std::filesystem::path> script;
    std::filesystem::path shots = "build/shots";
    // Saves a PNG of every menu screen into DIR and exits.
    std::optional<std::filesystem::path> screens;
    // The level that mini-game begins with, 1 is the first.
    int level = 1;
    // Plays this script drawing every frame and reports how long the frames take.
    std::optional<std::filesystem::path> perf;
    // The slowest frame time, milliseconds, that 95 of 100 frames may take in --perf.
    double perf_budget = 10.0;
};

// Throws std::invalid_argument for an unknown option or a missing value.
Options parse_options(int argc, char** argv);

// --assets DIR, otherwise ./assets, otherwise assets next to the game (release archive),
// otherwise assets next to the build folder.
std::filesystem::path find_assets(const Options& options);

} // namespace ce::app
