#include "render/sprites.hpp"

#include <rlgl.h>

#include <algorithm>
#include <iostream>
#include <utility>

namespace ce::render
{

namespace fs = std::filesystem;

SpriteSet::SpriteSet(fs::path dir, std::string only)
    : dir_(std::move(dir))
    , only_(std::move(only))
{
}

SpriteSet::~SpriteSet()
{
    for (const Texture2D& texture : textures_)
    {
        UnloadTexture(texture);
    }
}

const std::vector<Texture2D>& SpriteSet::textures()
{
    if (loaded_)
    {
        return textures_;
    }
    loaded_ = true;
    if (!fs::is_directory(dir_))
    {
        return textures_;
    }
    std::vector<fs::path> files;
    for (const fs::directory_entry& entry : fs::directory_iterator(dir_))
    {
        const bool wanted = only_.empty() || entry.path().stem() == only_;
        if (entry.is_regular_file() && entry.path().extension() == ".png" && wanted)
        {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end());
    for (const fs::path& file : files)
    {
        Texture2D texture = LoadTexture(file.string().c_str());
        if (!IsTextureValid(texture))
        {
            std::cerr << "circus_elephant: cannot load " << file.string() << "\n";
            continue;
        }
        GenTextureMipmaps(&texture);
        SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
        SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
        textures_.push_back(texture);
    }
    return textures_;
}

namespace
{

// The part of the picture between the texture coordinates on an upright rectangle.
void picture_quad(const Texture2D& texture, Rectangle from, Rectangle where, float z, Color tint)
{
    rlSetTexture(texture.id);
    rlBegin(RL_QUADS);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    rlNormal3f(0.0f, 0.0f, 1.0f);
    rlTexCoord2f(from.x, from.y);
    rlVertex3f(where.x, where.y + where.height, z);
    rlTexCoord2f(from.x, from.y + from.height);
    rlVertex3f(where.x, where.y, z);
    rlTexCoord2f(from.x + from.width, from.y + from.height);
    rlVertex3f(where.x + where.width, where.y, z);
    rlTexCoord2f(from.x + from.width, from.y);
    rlVertex3f(where.x + where.width, where.y + where.height, z);
    rlEnd();
    rlSetTexture(rlGetTextureIdDefault());
}

} // namespace

void draw_picture(const Texture2D& texture, Vector3 feet, float height, Color tint, bool mirrored)
{
    const float width = height * static_cast<float>(texture.width) / texture.height;
    const Rectangle whole =
        mirrored ? Rectangle{1.0f, 0.0f, -1.0f, 1.0f} : Rectangle{0.0f, 0.0f, 1.0f, 1.0f};
    picture_quad(texture, whole, Rectangle{feet.x - width / 2.0f, feet.y, width, height}, feet.z,
                 tint);
}

void draw_picture_part(const Texture2D& texture, Rectangle part, Vector3 centre, Vector2 size,
                       Color tint)
{
    picture_quad(texture, part,
                 Rectangle{centre.x - size.x / 2.0f, centre.y - size.y / 2.0f, size.x, size.y},
                 centre.z, tint);
}

} // namespace ce::render
