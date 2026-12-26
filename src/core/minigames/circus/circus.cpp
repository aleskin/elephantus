#include "core/minigames/circus/circus.hpp"

#include "core/minigames/circus/settings/config.hpp"

namespace ce::core::circus
{

const MinigameInfo info{"circus", PlayStyle::Turns, &check_config};

const MinigameInfo& Rules::info()
{
    return circus::info;
}

Tunables Rules::read_tunables(const KvDocument& config)
{
    return circus::read_tunables(config);
}

std::filesystem::path campaign_path(const std::filesystem::path& assets)
{
    return core::campaign_path(assets, info.id);
}

} // namespace ce::core::circus
