#include "render/models.hpp"

#include "core/text/kv_file.hpp"
#include "render/soft_shapes.hpp"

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
constexpr std::chrono::seconds parts_check_interval{1};
constexpr int round_slices = 18;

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

std::optional<Model> load_mesh(const fs::path& dir, std::string_view name)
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
    return model;
}

unsigned char times(unsigned char colour, unsigned char tint)
{
    return static_cast<unsigned char>(colour * tint / 255);
}

Color part_colour(const core::PartColor& colour, Color tint)
{
    return Color{times(colour.r, tint.r), times(colour.g, tint.g), times(colour.b, tint.b), tint.a};
}

// A shape filling the box from -0.5 to 0.5 on every axis.
void draw_unit_shape(core::PartShape shape, Color colour)
{
    constexpr Vector3 bottom{0.0f, -0.5f, 0.0f};
    constexpr Vector3 top{0.0f, 0.5f, 0.0f};
    switch (shape)
    {
    case core::PartShape::Box:
        soft_cube(Vector3{}, Vector3{1.0f, 1.0f, 1.0f}, colour);
        break;
    case core::PartShape::Sphere:
        soft_sphere(Vector3{}, 0.5f, colour, round_slices);
        break;
    case core::PartShape::Cylinder:
        soft_cylinder(bottom, top, 0.5f, 0.5f, colour, round_slices);
        break;
    case core::PartShape::Cone:
        soft_cylinder(bottom, top, 0.5f, 0.0f, colour, round_slices);
        break;
    }
}

PartMove move_of(std::span<const PartMove> moves, std::string_view name)
{
    for (const PartMove& move : moves)
    {
        if (move.name == name)
        {
            return move;
        }
    }
    return PartMove{};
}

void draw_part(const core::PartModel& model, int index, Color tint, std::span<const PartMove> moves)
{
    const core::Part& part = model.parts[static_cast<std::size_t>(index)];
    const PartMove move = move_of(moves, part.name);
    rlPushMatrix();
    rlTranslatef(static_cast<float>(part.place.x) + move.shift.x,
                 static_cast<float>(part.place.y) + move.shift.y,
                 static_cast<float>(part.place.z) + move.shift.z);
    rlRotatef(static_cast<float>(part.turn.x), 1.0f, 0.0f, 0.0f);
    rlRotatef(static_cast<float>(part.turn.y), 0.0f, 1.0f, 0.0f);
    rlRotatef(static_cast<float>(part.turn.z), 0.0f, 0.0f, 1.0f);
    if (move.swing != 0.0f)
    {
        const float hang = static_cast<float>(part.size.y) / 2.0f;
        rlTranslatef(0.0f, hang, 0.0f);
        rlRotatef(move.swing, 0.0f, 0.0f, 1.0f);
        rlTranslatef(0.0f, -hang, 0.0f);
    }
    rlPushMatrix();
    rlScalef(static_cast<float>(part.size.x), static_cast<float>(part.size.y),
             static_cast<float>(part.size.z));
    draw_unit_shape(part.shape, part_colour(part.color, tint));
    rlPopMatrix();
    for (std::size_t child = 0; child < model.parts.size(); ++child)
    {
        if (model.parts[child].parent == index)
        {
            draw_part(model, static_cast<int>(child), tint, moves);
        }
    }
    rlPopMatrix();
}

void draw_parts(const core::PartModel& model, const core::ModelFit& fit, Color tint,
                std::span<const PartMove> moves)
{
    const auto scale = static_cast<float>(fit.scale);
    rlPushMatrix();
    rlTranslatef(static_cast<float>(fit.x), static_cast<float>(fit.y), static_cast<float>(fit.z));
    rlRotatef(static_cast<float>(fit.turn), 0.0f, 1.0f, 0.0f);
    rlScalef(scale, scale, scale);
    for (std::size_t i = 0; i < model.parts.size(); ++i)
    {
        if (model.parts[i].parent < 0)
        {
            draw_part(model, static_cast<int>(i), tint, moves);
        }
    }
    rlPopMatrix();
}

} // namespace

Models::Models(fs::path dir)
    : dir_(std::move(dir))
{
}

Models::~Models()
{
    for (auto& [name, entry] : models_)
    {
        if (entry.model && entry.model->mesh)
        {
            UnloadModel(*entry.model->mesh);
        }
    }
}

void Models::reload_parts(Entry& entry, std::string_view name)
{
    entry.checked = std::chrono::steady_clock::now();
    std::error_code code;
    const auto written = fs::last_write_time(entry.parts_file, code);
    if (code || (entry.seen && *entry.seen == written))
    {
        return;
    }
    entry.seen = written;
    try
    {
        core::PartModel parts = core::read_part_model(core::load_kv_file(entry.parts_file));
        entry.model = GameModel{std::nullopt, std::move(parts),
                                load_fit(dir_ / (std::string{name} + ".txt"))};
        std::cout << "circus_elephant: model " << entry.parts_file.string() << std::endl;
    }
    catch (const std::exception& error)
    {
        std::cerr << "circus_elephant: " << entry.parts_file.string() << ": " << error.what()
                  << (entry.model ? "; the last good model stays\n"
                                  : "; drawing the grey blocks\n");
    }
}

const GameModel* Models::find(std::string_view name)
{
    auto it = models_.find(name);
    if (it == models_.end())
    {
        Entry entry;
        if (std::optional<Model> mesh = load_mesh(dir_, name))
        {
            entry.model = GameModel{mesh, {}, load_fit(dir_ / (std::string{name} + ".txt"))};
        }
        else
        {
            entry.parts_file = dir_ / (std::string{name} + ".parts.txt");
            reload_parts(entry, name);
        }
        it = models_.emplace(std::string{name}, std::move(entry)).first;
    }
    else if (!it->second.parts_file.empty() &&
             std::chrono::steady_clock::now() - it->second.checked >= parts_check_interval)
    {
        reload_parts(it->second, name);
    }
    return it->second.model ? &*it->second.model : nullptr;
}

void draw_model(const GameModel& model, Vector3 feet, Vector3 pivot, float roll, Color tint,
                std::span<const PartMove> moves)
{
    const core::ModelFit& fit = model.fit;
    const auto scale = static_cast<float>(fit.scale);
    rlPushMatrix();
    rlTranslatef(pivot.x, pivot.y, pivot.z);
    rlRotatef(roll, 0.0f, 0.0f, 1.0f);
    rlTranslatef(feet.x - pivot.x, feet.y - pivot.y, feet.z - pivot.z);
    if (model.mesh)
    {
        DrawModelEx(*model.mesh,
                    Vector3{static_cast<float>(fit.x), static_cast<float>(fit.y),
                            static_cast<float>(fit.z)},
                    Vector3{0.0f, 1.0f, 0.0f}, static_cast<float>(fit.turn),
                    Vector3{scale, scale, scale}, tint);
    }
    else
    {
        draw_parts(model.parts, fit, tint, moves);
    }
    rlPopMatrix();
}

} // namespace ce::render
