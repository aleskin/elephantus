#pragma once

#include "core/party/minigame.hpp"
#include "core/text/kv_file.hpp"
#include "render/minigame_play.hpp"

#include <filesystem>
#include <memory>

namespace ce::render::street
{

// Loads the levels of the street from the assets; drawn like the elephant's circus, only the place
// and the music are its own.
std::unique_ptr<MinigamePlay> start(const std::filesystem::path& assets,
                                    const core::KvDocument& config, core::MinigameSetup setup);

} // namespace ce::render::street
