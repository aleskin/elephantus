#include "core/minigames/circus/circus.hpp"
#include "core/minigames/common/level_header.hpp"
#include "core/minigames/snake/snake.hpp"
#include "core/minigames/street/street.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <iterator>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace
{

const fs::path assets{CE_ASSETS_DIR};

// The tunes of a level; every one must have a file.
std::vector<std::string> tunes_of(const std::string& music, const fs::path& level)
{
    std::istringstream words(music);
    const std::vector<std::string> tunes{std::istream_iterator<std::string>(words), {}};
    EXPECT_FALSE(tunes.empty()) << level;
    for (const std::string& tune : tunes)
    {
        EXPECT_TRUE(fs::is_regular_file(assets / "sounds" / "music" / (tune + ".ogg")))
            << level << ": " << tune;
    }
    return tunes;
}

} // namespace

TEST(LevelMusic, IsReadFromTheLevelFile)
{
    const auto level = ce::core::snake::parse_level(
        ce::core::parse_kv("[level]\nlength = 10\nmusic = snake friend_east\n"));
    EXPECT_EQ(level.music, "snake friend_east");
    const auto silent = ce::core::snake::parse_level(ce::core::parse_kv("[level]\nlength = 10\n"));
    EXPECT_EQ(silent.music, "");
}

TEST(LevelMusic, ALevelWithSeveralTunesPlaysOneOfThem)
{
    using ce::core::tune_of;
    EXPECT_EQ(tune_of("a  b c", 0), "a");
    EXPECT_EQ(tune_of("a  b c", 1), "b");
    EXPECT_EQ(tune_of("a  b c", 2), "c");
    EXPECT_EQ(tune_of("a  b c", 3), "a");
    EXPECT_EQ(tune_of("a", 12345), "a");
    EXPECT_EQ(tune_of("", 12345), "");
}

// Owner (2026-12-30): eastern tunes only, and more than one.
TEST(LevelMusic, EveryLevelOfTheSnakeHasEasternTunes)
{
    for (const fs::path& path :
         ce::core::load_campaign(ce::core::snake::campaign_path(assets)).levels)
    {
        const auto tunes = tunes_of(ce::core::snake::load_level(path).music, path);
        for (const std::string& tune : tunes)
        {
            EXPECT_TRUE(tune == "snake" || tune.ends_with("_east")) << tune;
        }
        EXPECT_GE(tunes.size(), 2U) << path;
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
            const auto tunes = tunes_of(level.music, path);
            (level.clown ? bosses : plain).insert(tunes.begin(), tunes.end());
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

// Owner (2026-12-30): the mice before the boss have the tune of the boss, but not the angry one.
TEST(LevelMusic, TheLevelBeforeABossHasItsTuneSoft)
{
    for (const fs::path& campaign :
         {ce::core::circus::campaign_path(assets), ce::core::street::campaign_path(assets)})
    {
        const auto levels = ce::core::load_campaign(campaign).levels;
        ASSERT_GE(levels.size(), 2U);
        const std::string boss = ce::core::circus::load_level(levels.back()).music;
        const std::string mice = ce::core::circus::load_level(levels[levels.size() - 2]).music;
        EXPECT_EQ(mice, boss.substr(0, boss.find('_')) + "_mystery") << campaign;
    }
}
