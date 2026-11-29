#pragma once

#include "core/settings/model_fit.hpp"

#include <raylib.h>

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace ce::render
{

struct GameModel
{
    Model model;
    core::ModelFit fit;
};

// The models of assets/models/: <name>.glb (or .gltf, .obj) and its fit <name>.txt.
// A new model = a new file, no code (CEL-00067-02). No file or a broken one - find()
// gives nullptr and the game draws its grey blocks. Create after the window opens,
// destroy before it closes.
class Models
{
public:
    explicit Models(std::filesystem::path dir);
    Models(const Models&) = delete;
    Models& operator=(const Models&) = delete;
    ~Models();

    // Loads on the first call; problems go to the console once.
    const GameModel* find(std::string_view name);

private:
    std::filesystem::path dir_;
    std::map<std::string, std::optional<GameModel>, std::less<>> models_;
};

// The model with its feet at `feet`, turned by `roll` degrees around the axis the camera
// looks along (a salto) about `pivot`.
void draw_model(const GameModel& model, Vector3 feet, Vector3 pivot, float roll, Color tint);

} // namespace ce::render
