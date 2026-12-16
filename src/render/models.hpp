#pragma once

#include "core/art/part_model.hpp"
#include "core/settings/model_fit.hpp"

#include <raylib.h>

#include <chrono>
#include <filesystem>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace ce::render
{

// A model file (.glb) or, without one, a model of simple parts (CEL-00093).
struct GameModel
{
    std::optional<Model> mesh;
    core::PartModel parts;
    core::ModelFit fit;
};

// The models of assets/models/: <name>.glb (or .gltf, .obj), else <name>.parts.txt, and the
// fit <name>.txt for either. A new model = a new file, no code (CEL-00067-02). The parts file
// is read again when it changes, so an edit shows in the game within a second; a broken edit
// goes to the console and the last good model stays. No model - find() gives nullptr and the
// game draws its grey blocks. Create after the window opens, destroy before it closes.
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
    struct Entry
    {
        std::optional<GameModel> model;
        // Empty for a .glb model: those are read once.
        std::filesystem::path parts_file;
        std::optional<std::filesystem::file_time_type> seen;
        std::chrono::steady_clock::time_point checked;
    };

    void reload_parts(Entry& entry, std::string_view name);

    std::filesystem::path dir_;
    std::map<std::string, Entry, std::less<>> models_;
};

// One frame of an animation for one part of a parts model: `swing` degrees around the axis
// the camera looks along, about the top of the part (a leg, an ear, a tail swings from where
// it hangs), positive - the bottom goes forward (+x); `shift` metres in the frame of the part
// it hangs on. Children move along.
struct PartMove
{
    std::string_view name;
    float swing = 0.0f;
    Vector3 shift{};
};

// The model with its feet at `feet`, turned by `roll` degrees around the axis the camera
// looks along (a salto) about `pivot`. `tint` multiplies the colours. `moves` animate the
// parts of a parts model; a .glb model stands still.
void draw_model(const GameModel& model, Vector3 feet, Vector3 pivot, float roll, Color tint,
                std::span<const PartMove> moves = {});

} // namespace ce::render
