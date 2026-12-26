#pragma once

#include "core/input/controls.hpp"
#include "core/party/progress.hpp"
#include "core/party/records.hpp"

#include <filesystem>
#include <optional>
#include <string>

// What the player's files keep between runs (core/settings/user_files). An error never stops
// the game: it goes to the console.
namespace ce::app
{

// The controls the player saved in "Settings" -> "Controls"; nullopt means the defaults.
// A broken file is reported and the defaults are used, the file stays as it is.
std::optional<core::Controls> load_saved_controls(core::PadLayout layout);
void save_controls(const core::Controls& controls);

// The language chosen in "Settings" -> "Language"; empty when none was chosen.
std::string saved_language();
// The texts of assets/lang/<code>.txt over English; English alone when that file is missing
// or broken.
void set_language(const std::filesystem::path& assets, const std::string& code);
// "Settings" -> "Language": `step` languages on, round the list of assets/lang; kept.
void step_language(const std::filesystem::path& assets, int step);

// A broken records file is put aside as records.txt.broken.
core::Records load_saved_records();
void save_records(const core::Records& records);

// A broken save file is put aside as save.txt.broken, the game starts over and says so in
// `note`.
core::Progress load_saved_progress(std::string& note);
void save_progress(const core::Progress& progress);

} // namespace ce::app
