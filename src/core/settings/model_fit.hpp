#pragma once

#include "core/text/kv_file.hpp"

namespace ce::core
{

// How a model from assets/models/<name>.glb fits the game: the file next to it,
// <name>.txt, so a new model is placed without touching the code (CEL-00067-02).
// The game looks from the side, x to the right, y up; the model should face +x.
struct ModelFit
{
    double scale = 1.0;
    // Degrees around the vertical axis, to turn the model to face +x.
    double turn = 0.0;
    // Metres, moves the model from the point the game puts it at (its feet).
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

// Keys: scale, turn, x, y, z - all optional, outside any [section]. Throws KvError on an
// unknown key, a section, a bad number or a scale that is not above zero.
ModelFit read_model_fit(const KvDocument& document);

} // namespace ce::core
