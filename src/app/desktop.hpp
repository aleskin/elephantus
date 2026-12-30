#pragma once

#include <filesystem>
#include <string>

namespace ce::app
{

// The elephant of assets/icon/*.png as the icon of the window; without the files - the default one.
void set_window_icon(const std::filesystem::path& assets);

// Shows why the game cannot go on in a window where the game has no console (Windows).
void show_fatal_error(const std::string& text);

} // namespace ce::app
