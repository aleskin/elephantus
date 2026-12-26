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

void draw_picture(const Texture2D& texture, Vector3 feet, float height, Color tint, bool mirrored)
{
    const float width = height * static_cast<float>(texture.width) / texture.height;
    const float left = feet.x - width / 2.0f;
    const float right = feet.x + width / 2.0f;
    const float top = feet.y + height;
    const float u_left = mirrored ? 1.0f : 0.0f;
    const float u_right = 1.0f - u_left;
    rlSetTexture(texture.id);
    rlBegin(RL_QUADS);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    rlNormal3f(0.0f, 0.0f, 1.0f);
    rlTexCoord2f(u_left, 0.0f);
    rlVertex3f(left, top, feet.z);
    rlTexCoord2f(u_left, 1.0f);
    rlVertex3f(left, feet.y, feet.z);
    rlTexCoord2f(u_right, 1.0f);
    rlVertex3f(right, feet.y, feet.z);
    rlTexCoord2f(u_right, 0.0f);
    rlVertex3f(right, top, feet.z);
    rlEnd();
    rlSetTexture(rlGetTextureIdDefault());
}

} // namespace ce::render
