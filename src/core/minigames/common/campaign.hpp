#pragma once

#include "core/text/kv_file.hpp"

#include <filesystem>
#include <string_view>
#include <vector>

namespace ce::core
{

// The order of levels of a mini-game: campaign.txt with one [level] section per level,
// file = level_01.txt.
struct Campaign
{
    std::vector<std::filesystem::path> levels;
};

Campaign parse_campaign(const KvDocument& document, const std::filesystem::path& folder);
Campaign load_campaign(const std::filesystem::path& path);

// assets/minigames/<id>/levels/campaign.txt
std::filesystem::path campaign_path(const std::filesystem::path& assets, std::string_view id);

// Keys before the first section are a mistake: they belong under [section].
void reject_loose_keys(const KvDocument& document, std::string_view section);

} // namespace ce::core
