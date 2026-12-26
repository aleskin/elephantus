#include "app/save_picture.hpp"

#include <stdexcept>

namespace ce::app
{

void save_picture(RenderTexture2D target, const std::filesystem::path& path)
{
    Image image = LoadImageFromTexture(target.texture);
    ImageFlipVertical(&image);
    const bool saved = ExportImage(image, path.string().c_str());
    UnloadImage(image);
    if (!saved)
    {
        throw std::runtime_error("cannot save " + path.string());
    }
}

} // namespace ce::app
