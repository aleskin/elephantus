#pragma once

namespace ce::render
{

// The stage line (CEL-00126, owner 2026-12-17): the hero and everything it meets - obstacles,
// podium, perch, distance marks - stand on one horizontal line along x. Only the hall and the
// camera are placed in the world; everything else is drawn in the line's frame: z = 0 is the
// line, +z towards the screen. Move `z` of a mini-game's line and all of it moves together.
struct StageLine
{
    // Where the line is in the world; minus - farther from the screen, towards the audience.
    float z = 0.0f;
};

// The front of what stands on the path and is passed in front of or climbed on - the drum, the
// podium: about where the heroes' front is. Such things grow backwards from here, so what looks
// nearer on screen (lower) is also drawn in front: a hero is never "behind" a thing that stands
// farther back.
inline constexpr float path_front = 0.25f;

// z of the middle of something `depth` deep that stands with its front at path_front.
constexpr float behind_path_front(float depth)
{
    return path_front - depth / 2.0f;
}

// While this lives, drawing is in the frame of `line`. Inside BeginMode3D, after the hall.
class OnStageLine
{
public:
    explicit OnStageLine(const StageLine& line);
    ~OnStageLine();
    OnStageLine(const OnStageLine&) = delete;
    OnStageLine& operator=(const OnStageLine&) = delete;
};

// Owner (2026-12-21, CEL-00133): what the hero jumps over stands right on the line, like the
// ring the hero jumps through - its middle at z = 0, not pushed back. A soft shadow on the
// floor under the hero and under every obstacle shows they are on one line.
inline constexpr float line_middle = 0.0f;

// Under a box standing on the floor, soft around its edges: without it the box seems to float.
void draw_box_shadow(float x, float z, float half_width, float half_depth);

// A soft round shadow on the floor of the line at `x`: `half_width` along x, `half_depth`
// along z. Writes no depth: whatever stands on it is drawn over it.
void draw_floor_shadow(float x, float half_width, float half_depth);

// On the line: a mark on the sand every 5 metres across it, the hero walking along their
// middle (CEL-00136), and the white finish line
// across it at `length` if `finish_line`.
void draw_distance_marks(float length, bool finish_line);

} // namespace ce::render
