#include "core/minigames/snake/snake.hpp"

#include "core/minigames/snake/settings/config.hpp"

namespace ce::core::snake
{

const MinigameInfo info{"snake", PlayStyle::Turns, &check_config};

const MinigameInfo& Rules::info()
{
    return snake::info;
}

Tunables Rules::read_tunables(const KvDocument& config)
{
    return snake::read_tunables(config);
}

std::filesystem::path campaign_path(const std::filesystem::path& assets)
{
    return core::campaign_path(assets, info.id);
}

} // namespace ce::core::snake
