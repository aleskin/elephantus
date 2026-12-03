#include "core/art/part_model.hpp"

#include <array>
#include <sstream>
#include <string>

namespace ce::core
{

namespace
{

constexpr std::array<std::string_view, 13> keys = {
    "name", "parent", "shape",  "width",  "height", "depth", "x",
    "y",    "z",      "turn_x", "turn_y", "turn_z", "color",
};

void check_keys(const KvSection& section)
{
    for (const KvEntry& entry : section.entries())
    {
        bool known = false;
        for (const std::string_view key : keys)
        {
            known = known || key == entry.key;
        }
        if (!known)
        {
            throw KvError(entry.line, "unknown key '" + entry.key + "'");
        }
    }
}

PartShape read_shape(const KvSection& section)
{
    const KvEntry* entry = section.find("shape");
    if (entry == nullptr || entry->value == "box")
    {
        return PartShape::Box;
    }
    if (entry->value == "sphere")
    {
        return PartShape::Sphere;
    }
    if (entry->value == "cylinder")
    {
        return PartShape::Cylinder;
    }
    if (entry->value == "cone")
    {
        return PartShape::Cone;
    }
    throw KvError(entry->line, "shape '" + entry->value + "' - only box, sphere, cylinder, cone");
}

double read_size(const KvSection& section, std::string_view key)
{
    const double value = section.number(key, 1.0);
    if (value <= 0.0)
    {
        throw KvError(section.find(key)->line, std::string{key} + " must be above zero");
    }
    return value;
}

PartColor read_color(const KvSection& section)
{
    const KvEntry* entry = section.find("color");
    if (entry == nullptr)
    {
        return {};
    }
    std::istringstream in(entry->value);
    std::array<int, 3> rgb{};
    std::string rest;
    if (!(in >> rgb[0] >> rgb[1] >> rgb[2]) || (in >> rest))
    {
        throw KvError(entry->line, "color is three numbers 0..255: R G B");
    }
    for (const int value : rgb)
    {
        if (value < 0 || value > 255)
        {
            throw KvError(entry->line, "color is three numbers 0..255: R G B");
        }
    }
    return PartColor{static_cast<std::uint8_t>(rgb[0]), static_cast<std::uint8_t>(rgb[1]),
                     static_cast<std::uint8_t>(rgb[2])};
}

} // namespace

int PartModel::find(std::string_view name) const
{
    for (std::size_t i = 0; i < parts.size(); ++i)
    {
        if (parts[i].name == name)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

PartModel read_part_model(const KvDocument& document)
{
    PartModel model;
    for (const KvSection& section : document.sections)
    {
        if (section.name().empty() && section.entries().empty())
        {
            continue;
        }
        if (section.name() != "part")
        {
            throw KvError(section.line(), "only [part] sections here");
        }
        check_keys(section);
        Part part;
        part.name = section.require_text("name");
        if (model.find(part.name) >= 0)
        {
            throw KvError(section.find("name")->line, "part '" + part.name + "' twice");
        }
        const KvEntry* parent = section.find("parent");
        if (parent != nullptr && !parent->value.empty())
        {
            part.parent = model.find(parent->value);
            if (part.parent < 0)
            {
                throw KvError(parent->line,
                              "no part '" + parent->value + "' above to hang this one on");
            }
        }
        part.shape = read_shape(section);
        part.size = PartVector{read_size(section, "width"), read_size(section, "height"),
                               read_size(section, "depth")};
        part.place = PartVector{section.number("x", 0.0), section.number("y", 0.0),
                                section.number("z", 0.0)};
        part.turn = PartVector{section.number("turn_x", 0.0), section.number("turn_y", 0.0),
                               section.number("turn_z", 0.0)};
        part.color = read_color(section);
        model.parts.push_back(part);
    }
    return model;
}

} // namespace ce::core
