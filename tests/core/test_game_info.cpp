#include "core/game_info.hpp"

#include <gtest/gtest.h>

#include <regex>
#include <string>

TEST(GameInfo, TitleIsElephantus)
{
    EXPECT_EQ(ce::core::game_title(), "Elephantus");
}

TEST(GameInfo, VersionIsMajorMinorPatchFromMakefileVersion)
{
    const std::string version{ce::core::game_version()};
    EXPECT_EQ(version, CE_VERSION);
    EXPECT_TRUE(std::regex_match(version, std::regex{R"(\d+\.\d+\.\d+)"})) << version;
}

TEST(GameInfo, CreditsArePapaSashaAndPolina)
{
    const auto credits = ce::core::game_credits();
    ASSERT_EQ(credits.size(), 3U);
    EXPECT_TRUE(credits[0].heading);
    EXPECT_EQ(credits[1].text, "credits.papa");
    EXPECT_FALSE(credits[1].heading);
    EXPECT_EQ(credits[2].text, "credits.polina");
}
