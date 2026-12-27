#pragma once

#include <span>
#include <string_view>

namespace ce::core
{

std::string_view game_title();
// MAJOR.MINOR.PATCH from Makefile.version.
std::string_view game_version();

// One line of the credits: a heading (the role) or a name under it.
struct CreditsLine
{
    // The key of the text in the language files: "credits.papa".
    std::string_view text;
    bool heading = false;
};

// Who made the game, role by role, top to bottom (owner, 2026-12-27).
std::span<const CreditsLine> game_credits();

} // namespace ce::core
