#pragma once

#include "core/text/kv_file.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ce::core
{

enum class PartShape
{
    Box,
    Sphere,
    Cylinder,
    Cone,
};

struct PartVector
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct PartColor
{
    std::uint8_t r = 200;
    std::uint8_t g = 200;
    std::uint8_t b = 200;
};

// One simple shape of a model (CEL-00093). Sizes and places are in metres; the model faces
// +x, y is up, z looks at the camera, its feet are at zero.
struct Part
{
    std::string name;
    // Index of the part it hangs on in PartModel::parts, -1 for the model itself. The parent
    // always comes earlier, so drawing in order meets the parent first.
    int parent = -1;
    PartShape shape = PartShape::Box;
    // Width (x), height (y), depth (z) of the box the shape fills.
    PartVector size{1.0, 1.0, 1.0};
    // The centre, from the parent's centre (or from the feet) in the parent's turned frame.
    PartVector place;
    // Degrees about x, then y, then z, about the part's own centre; children turn with it.
    PartVector turn;
    PartColor color;
};

struct PartModel
{
    std::vector<Part> parts;

    // -1 when there is no such part.
    int find(std::string_view name) const;
};

// A model file, assets/models/<name>.parts.txt: one [part] per part with the keys name,
// parent, shape (box, sphere, cylinder, cone), width, height, depth, x, y, z, turn_x,
// turn_y, turn_z, color ("R G B", 0..255). Throws KvError with the line on a typo, an
// unknown shape, a repeated name, a parent that is not above, a size not above zero or a
// bad colour.
PartModel read_part_model(const KvDocument& document);

} // namespace ce::core
