#include "core/party/cast.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <initializer_list>
#include <string>
#include <vector>

using ce::core::Cast;
using ce::core::Character;
using ce::core::KvError;
using ce::core::parse_cast;
using ce::core::parse_kv;
using ce::core::Progress;

namespace
{

const Cast sample = parse_cast(parse_kv("[character]\nid = elephant\npictures = elephant\n"
                                        "home = circus\nseat = 02\n\n"
                                        "[character]\nid = parrot\npictures = parrot\n"
                                        "home = snake\nseat = 02\n\n"
                                        "[character]\nid = feather\npictures = feather\n\n"
                                        "[character]\nid = girl\npictures = girl\nseat = 01\n"));

std::vector<std::string> ids(const std::vector<Character>& characters)
{
    std::vector<std::string> out;
    for (const Character& one : characters)
    {
        out.push_back(one.id);
    }
    return out;
}

Progress open(std::initializer_list<const char*> minigames)
{
    Progress progress;
    for (const char* id : minigames)
    {
        progress.unlock(id);
    }
    return progress;
}

} // namespace

TEST(Cast, ReadsEveryCharacterInOrder)
{
    ASSERT_EQ(sample.characters.size(), 4U);
    const Character* elephant = sample.find("elephant");
    ASSERT_NE(elephant, nullptr);
    EXPECT_EQ(elephant->pictures, "elephant");
    EXPECT_EQ(elephant->home, "circus");
    EXPECT_EQ(elephant->seat, "02");
    const Character* feather = sample.find("feather");
    ASSERT_NE(feather, nullptr);
    EXPECT_TRUE(feather->home.empty());
    EXPECT_TRUE(feather->seat.empty());
    EXPECT_EQ(sample.find("dragon"), nullptr);
}

TEST(Cast, WrongFilesAreShown)
{
    EXPECT_THROW(parse_cast(parse_kv("[character]\npictures = a\n")), KvError);
    EXPECT_THROW(parse_cast(parse_kv("[character]\nid = a\n")), KvError);
    EXPECT_THROW(parse_cast(parse_kv("[character]\nid = a\npictures = a\n"
                                     "[character]\nid = a\npictures = b\n")),
                 KvError);
    EXPECT_THROW(parse_cast(parse_kv("[hero]\nid = a\npictures = a\n")), KvError);
    EXPECT_THROW(parse_cast(parse_kv("id = a\n")), KvError);
    EXPECT_TRUE(parse_cast(parse_kv("# nobody yet\n")).characters.empty());
}

TEST(Cast, HeroesOfOtherOpenMinigamesSitInTheHall)
{
    const Progress all = open({"circus", "snake"});
    EXPECT_EQ(ids(hall_guests(sample, "circus", all)),
              (std::vector<std::string>{"parrot", "girl"}));
    EXPECT_EQ(ids(hall_guests(sample, "snake", all)),
              (std::vector<std::string>{"elephant", "girl"}));
}

TEST(Cast, AHeroComesToTheHallOnceItsMinigameIsOpen)
{
    EXPECT_EQ(ids(hall_guests(sample, "circus", open({"circus"}))),
              (std::vector<std::string>{"girl"}));
    EXPECT_EQ(ids(hall_guests(sample, "circus", open({"circus", "snake"}))),
              (std::vector<std::string>{"parrot", "girl"}));
}

TEST(Cast, TheGameFileIsRight)
{
    const Cast cast = ce::core::load_cast(std::filesystem::path{CE_ASSETS_DIR} / "cast.txt");
    for (const Character& one : cast.characters)
    {
        const std::filesystem::path pictures =
            std::filesystem::path{CE_ASSETS_DIR} / "sprites" / one.pictures;
        EXPECT_TRUE(std::filesystem::is_directory(pictures)) << one.id;
        if (!one.seat.empty())
        {
            EXPECT_TRUE(std::filesystem::exists(pictures / (one.seat + ".png"))) << one.id;
        }
    }
    EXPECT_NE(cast.find("elephant"), nullptr);
    EXPECT_NE(cast.find("parrot"), nullptr);
    EXPECT_NE(cast.find("snake"), nullptr);
    EXPECT_NE(cast.find("feather"), nullptr);
}

TEST(Cast, NoFileIsNobody)
{
    EXPECT_TRUE(ce::core::load_cast("/no/such/cast.txt").characters.empty());
}
