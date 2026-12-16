#pragma once

#include "core/text/kv_file.hpp"

#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace ce::core
{

// How many results of a mini-game are kept (owner, 2026-11-30).
inline constexpr std::size_t max_records = 10;

// One line of the table: who and how many points.
struct RecordEntry
{
    std::string name;
    int points = 0;

    bool operator==(const RecordEntry&) const = default;
};

// The name of a record from the old records file, which had only the points.
inline constexpr std::string_view unknown_record_name = "???";

// The best results of every mini-game, kept between runs in records.txt in the user data
// folder: up to max_records per mini-game, best first; equal points - the older one higher.
class Records
{
public:
    // 0 for a mini-game that has no record yet.
    int best(std::string_view id) const;
    // The first place; nullptr when there is none.
    const RecordEntry* top(std::string_view id) const;
    std::span<const RecordEntry> table(std::string_view id) const;
    // True when these points would get into the table: above zero and either the table is
    // not full yet or they beat its last line.
    bool qualifies(std::string_view id, int points) const;
    // The place these points would take, 0 is the first (a new record): below every line with
    // as many points or more.
    std::size_t place(std::string_view id, int points) const;
    // Puts the result into the table if it qualifies; its place, 0 is the first.
    std::optional<std::size_t> add(std::string_view id, std::string name, int points);

    const std::map<std::string, std::vector<RecordEntry>, std::less<>>& all() const;

private:
    std::map<std::string, std::vector<RecordEntry>, std::less<>> tables_;
};

// One section per result: [<mini-game id>] with "name" and "points". The old form with
// only "best = <points>" is read as a record of unknown_record_name.
Records parse_records(const KvDocument& document);
std::string format_records(const Records& records);
// No file yet = no records. Throws KvError when the file is broken.
Records load_records(const std::filesystem::path& path);

} // namespace ce::core
