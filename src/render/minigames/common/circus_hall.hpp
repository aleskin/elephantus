#pragma once

#include "core/party/cast.hpp"
#include "render/sprites.hpp"

#include <raylib.h>

#include <filesystem>
#include <memory>
#include <vector>

namespace ce::render
{

// Who sits in the hall: the people of assets/sprites/audience and, now and then, the heroes of
// the other mini-games with their seat pictures (CEL-00109, assets/cast.txt).
class Audience
{
public:
    Audience(const std::filesystem::path& assets, const std::vector<core::Character>& guests);

    const std::vector<Texture2D>& people();
    // One picture per guest whose picture is there.
    const std::vector<Texture2D>& guests();

private:
    SpriteSet people_;
    std::vector<std::unique_ptr<SpriteSet>> guest_sets_;
    std::vector<Texture2D> guests_;
    bool guests_loaded_ = false;
};

// `spectators` of the front rows jump up near `x` (CEL-00168).
struct HallCheer
{
    int spectators = 0;
    float x = 0.0f;
    float age = 0.0f; // seconds since they jumped up
};

// Where and how big the hall is drawn: the elephant's arena is 1, the small snake and parrot
// get a smaller hall closer to the camera.
struct HallView
{
    float scale = 1.0f;
    // The hall goes from `from_x` to `to_x` around the stage line at z = 0 (stage.hpp).
    float from_x = 0.0f;
    float to_x = 0.0f;
    // Only what is near the camera is drawn.
    float focus_x = 0.0f;
    double time = 0.0;
    HallCheer cheer{};
};

// The circus around a mini-game (CEL-00113, SPEC «Мир и графика», palette art/style.md): sand
// floor, red barrier with yellow stars, wooden stands full of spectators, the red-and-white
// tent wall with flags. Spectators are the pictures of `audience`; seats are the same every
// run. Drawn first, inside BeginMode3D.
void draw_circus_hall(Audience& audience, const HallView& view);

} // namespace ce::render
