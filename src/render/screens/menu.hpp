#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ce::render
{

struct ScreenArt;

// A menu screen: a heading, items one under another with the chosen one highlighted, and
// a hint about the buttons at the bottom.
void draw_menu(const std::string& heading, const std::vector<std::string>& items,
               std::size_t cursor, const std::string& hint);
// The heroes of a mini-game beside the menu: two - one on each side of it, one - on the right.
void draw_heroes_beside_list(std::string_view id, ScreenArt& art);

} // namespace ce::render
