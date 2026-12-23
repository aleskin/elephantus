#include "core/party/progress.hpp"

#include <cmath>
#include <sstream>
#include <string>

namespace ce::core
{

void Progress::add_points(int more)
{
    if (more > 0)
    {
        points += more;
    }
}

void Progress::unlock(std::string_view id)
{
    if (!id.empty())
    {
        unlocked.emplace(id);
    }
}

bool Progress::is_unlocked(std::string_view id) const
{
    return unlocked.contains(id);
}

namespace
{

constexpr std::string_view section_name = "progress";

int read_count(const KvSection& section, std::string_view key)
{
    const KvEntry* entry = section.find(key);
    if (entry == nullptr)
    {
        return 0;
    }
    const double value = parse_number(*entry);
    if (value < 0.0)
    {
        throw KvError(entry->line, std::string{key} + " must not be below zero");
    }
    return static_cast<int>(std::lround(value));
}

std::string_view trimmed(std::string_view text)
{
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string_view::npos)
    {
        return {};
    }
    const auto last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

std::set<std::string, std::less<>> read_list(const KvSection& section, std::string_view key)
{
    std::set<std::string, std::less<>> items;
    const std::string value = section.text(key, "");
    std::string_view rest = value;
    while (!rest.empty())
    {
        const auto comma = rest.find(',');
        const std::string_view item = trimmed(rest.substr(0, comma));
        if (!item.empty())
        {
            items.emplace(item);
        }
        rest = comma == std::string_view::npos ? std::string_view{} : rest.substr(comma + 1);
    }
    return items;
}

void write_list(std::ostringstream& out, std::string_view key,
                const std::set<std::string, std::less<>>& items)
{
    if (items.empty())
    {
        return;
    }
    out << key << " =";
    const char* separator = " ";
    for (const std::string& item : items)
    {
        out << separator << item;
        separator = ", ";
    }
    out << "\n";
}

} // namespace

Progress parse_progress(const KvDocument& document)
{
    for (const KvSection& section : document.sections)
    {
        if (section.name() != section_name && !section.entries().empty())
        {
            const int line = section.name().empty() ? section.entries().front().line
                                                    : section.line();
            throw KvError(line, "put keys under [progress]");
        }
    }
    Progress progress;
    const KvSection* section = document.first(section_name);
    if (section == nullptr)
    {
        return progress;
    }
    progress.points = read_count(*section, "points");
    progress.story_step = read_count(*section, "story_step");
    progress.unlocked = read_list(*section, "unlocked");
    progress.bought = read_list(*section, "bought");
    return progress;
}

std::string format_progress(const Progress& progress)
{
    std::ostringstream out;
    out << "# Elephantus: what the players keep between runs.\n\n[" << section_name << "]\n";
    out << "points = " << progress.points << "\n";
    out << "story_step = " << progress.story_step << "\n";
    write_list(out, "unlocked", progress.unlocked);
    write_list(out, "bought", progress.bought);
    return out.str();
}

Progress load_progress(const std::filesystem::path& path)
{
    if (!std::filesystem::exists(path))
    {
        return {};
    }
    return parse_progress(load_kv_file(path));
}

} // namespace ce::core
