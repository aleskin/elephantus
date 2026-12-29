#include "core/minigames/circus/circus.hpp"
#include "core/minigames/snake/snake.hpp"
#include "core/minigames/street/street.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <set>
#include <string>

namespace fs = std::filesystem;

namespace
{

const fs::path assets{CE_ASSETS_DIR};

void expect_file(const std::string& music, const fs::path& level)
{
    EXPECT_FALSE(music.empty()) << level;
    EXPECT_TRUE(fs::is_regular_file(assets / "sounds" / "music" / (music + ".ogg")))
        << level << ": " << music;
}

} // namespace

TEST(LevelMusic, IsReadFromTheLevelFile)
{
    const auto level = ce::core::snake::parse_level(
        ce::core::parse_kv("[level]\nlength = 10\nmusic = snake_calm\n"));
    EXPECT_EQ(level.music, "snake_calm");
    const auto silent = ce::core::snake::parse_level(ce::core::parse_kv("[level]\nlength = 10\n"));
    EXPECT_EQ(silent.music, "");
}

TEST(LevelMusic, EveryLevelOfTheSnakeHasAFile)
{
    for (const fs::path& path :
         ce::core::load_campaign(ce::core::snake::campaign_path(assets)).levels)
    {
        expect_file(ce::core::snake::load_level(path).music, path);
    }
}

// Owner (2026-12-29): a boss always has aggressive music of its own, plain levels calmer tunes.
TEST(LevelMusic, EveryBossHasATuneOfItsOwn)
{
    std::set<std::string> plain;
    std::set<std::string> bosses;
    std::size_t fights = 0;
    for (const fs::path& campaign :
         {ce::core::circus::campaign_path(assets), ce::core::street::campaign_path(assets)})
    {
        for (const fs::path& path : ce::core::load_campaign(campaign).levels)
        {
            const auto level = ce::core::circus::load_level(path);
            expect_file(level.music, path);
            (level.clown ? bosses : plain).insert(level.music);
            fights += level.clown ? 1 : 0;
        }
    }
    EXPECT_EQ(fights, 2U);
    EXPECT_EQ(bosses.size(), fights);
    for (const std::string& music : bosses)
    {
        EXPECT_FALSE(plain.contains(music)) << music;
    }
}
