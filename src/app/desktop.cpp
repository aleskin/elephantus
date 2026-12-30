#include "app/desktop.hpp"

#include <raylib.h>

#include <vector>

#ifdef _WIN32
// windows.h does not live with raylib.h: both have CloseWindow and ShowCursor.
extern "C" __declspec(dllimport) int __stdcall MessageBoxA(void* owner, const char* text,
                                                           const char* caption, unsigned int type);
#endif

namespace ce::app
{

void set_window_icon(const std::filesystem::path& assets)
{
    std::vector<Image> images;
    for (const char* file : {"16.png", "24.png", "32.png", "48.png", "64.png", "128.png"})
    {
        const std::filesystem::path path = assets / "icon" / file;
        if (!std::filesystem::exists(path))
        {
            continue;
        }
        Image image = LoadImage(path.string().c_str());
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        images.push_back(image);
    }
    if (!images.empty())
    {
        SetWindowIcons(images.data(), static_cast<int>(images.size()));
    }
    for (const Image& image : images)
    {
        UnloadImage(image);
    }
}

void show_fatal_error([[maybe_unused]] const std::string& text)
{
#if defined(_WIN32) && !defined(CE_DEV_TOOLS)
    constexpr unsigned int error_icon = 0x10;
    MessageBoxA(nullptr, text.c_str(), "Elephantus", error_icon);
#endif
}

} // namespace ce::app
