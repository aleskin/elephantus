#pragma once

#include <span>
#include <string_view>

namespace ce::core
{

std::string_view game_title();
// MAJOR.MINOR.PATCH from Makefile.version.
std::string_view game_version();

// One line of the credits: a heading ("who did what") or a name under it.
struct CreditsLine
{
    // The key of the text in the language files: "credits.papa".
    std::string_view text;
    bool heading = false;
};

// Who made the game, top to bottom (owner, 2026-11-16: for now papa Sasha and Polina).
std::span<const CreditsLine> game_credits();

} // namespace ce::core
