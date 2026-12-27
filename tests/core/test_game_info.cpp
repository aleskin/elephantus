#include "core/game_info.hpp"

#include <gtest/gtest.h>

#include <regex>
#include <string>
#include <string_view>
#include <vector>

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

// The names under a role, in the order of the credits.
static std::vector<std::string> people(std::string_view role)
{
    std::vector<std::string> names;
    bool here = false;
    for (const auto& line : ce::core::game_credits())
    {
        if (line.heading)
        {
            here = line.text == role;
        }
        else if (here)
        {
            names.emplace_back(line.text);
        }
    }
    return names;
}

TEST(GameInfo, CreditsSayWhoDidWhat)
{
    using Names = std::vector<std::string>;
    EXPECT_EQ(people("credits.designer"), Names{"credits.polina"});
    EXPECT_EQ(people("credits.artist"), Names{"credits.polina"});
    EXPECT_EQ(people("credits.composer"), Names{"credits.polina"});
    EXPECT_EQ(people("credits.programmer"), Names{"credits.papa"});
    EXPECT_EQ(people("credits.producer"), Names{"credits.papa"});
    EXPECT_EQ(people("credits.assistant"), Names{"credits.mama"});
    EXPECT_EQ(people("credits.tester"), (Names{"credits.polina", "credits.papa"}));
}

TEST(GameInfo, EveryRoleInTheCreditsHasAName)
{
    bool named = true;
    for (const auto& line : ce::core::game_credits())
    {
        EXPECT_TRUE(!line.heading || named) << line.text;
        named = !line.heading;
    }
    EXPECT_TRUE(named);
}
