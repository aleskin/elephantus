#pragma once

#include <raylib.h>

#include <filesystem>
#include <string>
#include <vector>

namespace ce::render
{

// The pictures of one folder, assets/sprites/<set>/*.png, in name order (CEL-00113). They are
// cut out of the AI pictures by `make art-cut`; a new picture = a new file, no code. Loaded on
// the first call (a script starts the game before the window opens); no folder - empty, and
// the scene draws without them. `only` (a file name without .png) takes just that picture.
// Destroy before the window closes.
class SpriteSet
{
public:
    explicit SpriteSet(std::filesystem::path dir, std::string only = "");
    SpriteSet(const SpriteSet&) = delete;
    SpriteSet& operator=(const SpriteSet&) = delete;
    ~SpriteSet();

    const std::vector<Texture2D>& textures();

private:
    std::filesystem::path dir_;
    std::string only_;
    std::vector<Texture2D> textures_;
    bool loaded_ = false;
};

// A flat picture standing upright and facing the camera (+z), its bottom middle at `feet`.
// `mirrored` turns it left to right.
void draw_picture(const Texture2D& texture, Vector3 feet, float height, Color tint,
                  bool mirrored = false);

// A part of a picture in the same way, its middle at `centre`; `part` - in shares of the picture,
// 0 to 1 from its top left corner.
void draw_picture_part(const Texture2D& texture, Rectangle part, Vector3 centre, Vector2 size,
                       Color tint);

} // namespace ce::render
