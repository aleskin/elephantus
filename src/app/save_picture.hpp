#pragma once

#include <raylib.h>

#include <filesystem>

namespace ce::app
{

// Saves what is drawn in `target` as a PNG. Throws std::runtime_error when it cannot.
void save_picture(RenderTexture2D target, const std::filesystem::path& path);

} // namespace ce::app
