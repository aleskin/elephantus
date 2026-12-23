#pragma once

#include "core/text/kv_file.hpp"

#include <filesystem>
#include <functional>
#include <set>
#include <string>
#include <string_view>

namespace ce::core
{

// What the players keep between runs (CEL-00042), in save.txt in the user data folder: the
// points of every run added up (to spend in the shop later, CEL-00041), the open mini-games,
// the bought things and the step of the story (CEL-00086). One for everybody until players
// get their own (CEL-00038).
struct Progress
{
    int points = 0;
    std::set<std::string, std::less<>> unlocked;
    std::set<std::string, std::less<>> bought;
    int story_step = 0;

    // Points below zero are not taken.
    void add_points(int more);
    void unlock(std::string_view id);
    bool is_unlocked(std::string_view id) const;

    bool operator==(const Progress&) const = default;
};

// [progress] with points, story_step, and unlocked / bought as lists "a, b, c".
Progress parse_progress(const KvDocument& document);
std::string format_progress(const Progress& progress);
// No file yet = a fresh start. Throws KvError when the file is broken.
Progress load_progress(const std::filesystem::path& path);

} // namespace ce::core
