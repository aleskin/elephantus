#include "render/models.hpp"

#include "core/text/kv_file.hpp"

#include <rlgl.h>

#include <array>
#include <exception>
#include <iostream>
#include <utility>

namespace ce::render
{

namespace
{

namespace fs = std::filesystem;

constexpr std::array<std::string_view, 3> extensions = {".glb", ".gltf", ".obj"};

std::optional<fs::path> model_file(const fs::path& dir, std::string_view name)
{
    for (const std::string_view extension : extensions)
    {
        fs::path path = dir / (std::string{name} + std::string{extension});
        if (fs::is_regular_file(path))
        {
            return path;
        }
    }
    return std::nullopt;
}

core::ModelFit load_fit(const fs::path& path)
{
    if (!fs::is_regular_file(path))
    {
        return {};
    }
    try
    {
        return core::read_model_fit(core::load_kv_file(path));
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: " << path.string() << ": " << error.what()
                  << "; the model is drawn as it is\n";
        return {};
    }
}

std::optional<GameModel> load(const fs::path& dir, std::string_view name)
{
    const std::optional<fs::path> path = model_file(dir, name);
    if (!path)
    {
        return std::nullopt;
    }
    Model model = LoadModel(path->string().c_str());
    if (!IsModelValid(model))
    {
        UnloadModel(model);
        std::cerr << "circus_elephant: cannot load " << path->string()
                  << "; drawing the grey blocks\n";
        return std::nullopt;
    }
    std::cout << "circus_elephant: model " << path->string() << std::endl;
    return GameModel{model, load_fit(dir / (std::string{name} + ".txt"))};
}

} // namespace

Models::Models(fs::path dir)
    : dir_(std::move(dir))
{
}

Models::~Models()
{
    for (auto& [name, model] : models_)
    {
        if (model)
        {
            UnloadModel(model->model);
        }
    }
}

const GameModel* Models::find(std::string_view name)
{
    auto it = models_.find(name);
    if (it == models_.end())
    {
        it = models_.emplace(std::string{name}, load(dir_, name)).first;
    }
    return it->second ? &*it->second : nullptr;
}

void draw_model(const GameModel& model, Vector3 feet, Vector3 pivot, float roll, Color tint)
{
    const core::ModelFit& fit = model.fit;
    const auto scale = static_cast<float>(fit.scale);
    rlPushMatrix();
    rlTranslatef(pivot.x, pivot.y, pivot.z);
    rlRotatef(roll, 0.0f, 0.0f, 1.0f);
    rlTranslatef(feet.x - pivot.x, feet.y - pivot.y, feet.z - pivot.z);
    DrawModelEx(
        model.model,
        Vector3{static_cast<float>(fit.x), static_cast<float>(fit.y), static_cast<float>(fit.z)},
        Vector3{0.0f, 1.0f, 0.0f}, static_cast<float>(fit.turn), Vector3{scale, scale, scale},
        tint);
    rlPopMatrix();
}

} // namespace ce::render
