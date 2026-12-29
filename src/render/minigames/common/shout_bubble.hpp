#pragma once

#include <raylib.h>

#include <span>
#include <string_view>

namespace ce::render
{

// A shout as in a comic book (owner, 2026-12-29, CEL-00178): a spiky bubble pops up over the mouth
// and fades. Drawn in screen pixels, after EndMode3D.
struct ShoutBubble
{
    std::string_view word;
    Color colour;
    Vector2 mouth;       // where the tail points
    Vector2 first_mouth; // where it was when it was shouted: the bubble never changes its side
    float side; // where the bubble would like to be: -1 to the left of it, 0 over it, 1 right
    float age;  // seconds since it popped up; below zero - not yet
};

inline constexpr float shout_time = 1.6f;

// In the order they were shouted: the next one makes room for those before; one
// without room is not drawn.
void draw_shouts(std::span<const ShoutBubble> shouts);

} // namespace ce::render
