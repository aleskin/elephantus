#include "core/party/records.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <sstream>
#include <utility>

namespace ce::core
{

int Records::best(std::string_view id) const
{
    const RecordEntry* first = top(id);
    return first == nullptr ? 0 : first->points;
}

const RecordEntry* Records::top(std::string_view id) const
{
    const std::span<const RecordEntry> lines = table(id);
    return lines.empty() ? nullptr : &lines.front();
}

std::span<const RecordEntry> Records::table(std::string_view id) const
{
    const auto found = tables_.find(id);
    if (found == tables_.end())
    {
        return {};
    }
    return found->second;
}

bool Records::qualifies(std::string_view id, int points) const
{
    if (points <= 0)
    {
        return false;
    }
    const std::span<const RecordEntry> lines = table(id);
    return lines.size() < max_records || points > lines.back().points;
}

std::size_t Records::place(std::string_view id, int points) const
{
    const std::span<const RecordEntry> lines = table(id);
    return static_cast<std::size_t>(std::ranges::count_if(
        lines, [points](const RecordEntry& line) { return line.points >= points; }));
}

std::optional<std::size_t> Records::add(std::string_view id, std::string name, int points)
{
    if (!qualifies(id, points))
    {
        return std::nullopt;
    }
    auto found = tables_.find(id);
    if (found == tables_.end())
    {
        found = tables_.emplace(std::string{id}, std::vector<RecordEntry>{}).first;
    }
    std::vector<RecordEntry>& lines = found->second;
    const auto place = std::find_if(lines.begin(), lines.end(),
                                    [points](const RecordEntry& line)
                                    {
                                        return line.points < points;
                                    });
    const auto index = static_cast<std::size_t>(std::distance(lines.begin(), place));
    lines.insert(place, RecordEntry{std::move(name), points});
    if (lines.size() > max_records)
    {
        lines.resize(max_records);
    }
    return index;
}

const std::map<std::string, std::vector<RecordEntry>, std::less<>>& Records::all() const
{
    return tables_;
}

namespace
{

int read_points(const KvSection& section, std::string_view key)
{
    const double points = section.require_number(key);
    if (points < 0.0)
    {
        throw KvError(section.find(key)->line, std::string{key} + " must not be below zero");
    }
    return static_cast<int>(std::lround(points));
}

} // namespace

Records parse_records(const KvDocument& document)
{
    Records records;
    for (const KvSection& section : document.sections)
    {
        if (section.name().empty())
        {
            if (!section.entries().empty())
            {
                throw KvError(section.entries().front().line,
                              "put keys under a section, e.g. [circus]");
            }
            continue;
        }
        if (section.find("best") != nullptr)
        {
            records.add(section.name(), std::string{unknown_record_name},
                        read_points(section, "best"));
            continue;
        }
        std::string name = section.require_text("name");
        if (name.empty())
        {
            throw KvError(section.find("name")->line, "name must not be empty");
        }
        records.add(section.name(), std::move(name), read_points(section, "points"));
    }
    return records;
}

std::string format_records(const Records& records)
{
    std::ostringstream out;
    out << "# Elephantus: the " << max_records << " best results of every mini-game, best first.\n";
    for (const auto& [id, lines] : records.all())
    {
        for (const RecordEntry& line : lines)
        {
            out << "\n[" << id << "]\nname = " << line.name << "\npoints = " << line.points << "\n";
        }
    }
    return out.str();
}

Records load_records(const std::filesystem::path& path)
{
    if (!std::filesystem::exists(path))
    {
        return {};
    }
    return parse_records(load_kv_file(path));
}

} // namespace ce::core
