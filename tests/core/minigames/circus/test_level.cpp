#include "core/minigames/circus/level/level.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <variant>
#include <vector>

using ce::core::KvError;
using ce::core::circus::Clown;
using ce::core::parse_kv;
using ce::core::circus::Hoop;
using ce::core::circus::LevelData;
using ce::core::circus::Mice;
using ce::core::circus::Podium;

namespace
{

LevelData level_from(std::string_view text)
{
    return ce::core::circus::parse_level(parse_kv(text));
}

int error_line(std::string_view text)
{
    try
    {
        level_from(text);
    }
    catch (const KvError& error)
    {
        return error.line();
    }
    return -1;
}

const std::filesystem::path levels_dir =
    std::filesystem::path{CE_ASSETS_DIR} / "minigames" / "circus" / "levels";

} // namespace

TEST(Level, ParsesHeaderAndHoopsSortedByX)
{
    const LevelData level = level_from("[level]\n"
                                       "title = Test\n"
                                       "location = arena\n"
                                       "length = 50\n"
                                       "start = 1,5\n"
                                       "[hoop]\nx = 30\n"
                                       "[hoop]\nx = 10\nheight = 2\nradius = 0.8\n");
    EXPECT_EQ(level.title, "Test");
    EXPECT_EQ(level.location, "arena");
    EXPECT_DOUBLE_EQ(level.length, 50.0);
    EXPECT_DOUBLE_EQ(level.start_x, 1.5);
    ASSERT_EQ(level.objects.size(), 2u);
    const Hoop& first = std::get<Hoop>(level.objects[0]);
    EXPECT_DOUBLE_EQ(first.x, 10.0);
    EXPECT_DOUBLE_EQ(first.height, 2.0);
    EXPECT_DOUBLE_EQ(first.radius, 0.8);
    EXPECT_DOUBLE_EQ(first.bottom(), 1.2);
    const Hoop& second = std::get<Hoop>(level.objects[1]);
    EXPECT_DOUBLE_EQ(second.x, 30.0);
    EXPECT_DOUBLE_EQ(second.height, Hoop::default_height);
    EXPECT_DOUBLE_EQ(second.radius, Hoop::default_radius);
}

TEST(Level, LevelWithoutObjectsIsValid)
{
    const LevelData level = level_from("[level]\nlocation = arena\nlength = 10\n");
    EXPECT_TRUE(level.objects.empty());
    EXPECT_DOUBLE_EQ(level.start_x, 0.0);
}

TEST(Level, SpeedUpIsZeroUnlessGiven)
{
    EXPECT_DOUBLE_EQ(level_from("[level]\nlocation = arena\nlength = 10\n").speed_up, 0.0);
    EXPECT_DOUBLE_EQ(
        level_from("[level]\nlocation = arena\nlength = 10\nspeed_up = 0.25\n").speed_up, 0.25);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 10\nspeed_up = -1\n"), 4);
}

TEST(Level, ErrorsPointAtTheRightLine)
{
    EXPECT_EQ(error_line("[hoop]\nx = 1\n"), 0);
    EXPECT_EQ(error_line("length = 10\n[level]\n"), 1);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 10\n[level]\n"), 4);
    EXPECT_EQ(error_line("[level]\nlocation = moon\nlength = 10\n"), 2);
    EXPECT_EQ(error_line("[level]\nlocation = arena\n"), 1);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 0\n"), 3);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 10\nstart = 10\n"), 4);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 10\n[clown]\n"), 4);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 10\n[hoop]\nheight = 2\n"), 4);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 10\n[hoop]\nx = 11\n"), 5);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 10\n[hoop]\nx = 5\nradius = 0\n"), 6);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 10\n[hoop]\nx = 5\nheight = 0.5\n"),
              4);
}

TEST(Level, ParsesPodium)
{
    const LevelData level = level_from("[level]\nlocation = arena\nlength = 20\n"
                                       "[podium]\nx = 18\nwidth = 3\nheight = 0.8\n");
    ASSERT_EQ(level.objects.size(), 1u);
    const Podium& podium = std::get<Podium>(level.objects[0]);
    EXPECT_DOUBLE_EQ(podium.x, 18.0);
    EXPECT_DOUBLE_EQ(podium.left(), 16.5);
    EXPECT_DOUBLE_EQ(podium.right(), 19.5);
    EXPECT_DOUBLE_EQ(podium.height, 0.8);
}

TEST(Level, ParsesMice)
{
    const LevelData level = level_from("[level]\nlocation = arena\nlength = 40\n"
                                       "[mice]\nx = 20\n"
                                       "[mice]\nx = 10\nbehind = 12\ngain = 3\n");
    ASSERT_EQ(level.objects.size(), 2u);
    const Mice& first = std::get<Mice>(level.objects[0]);
    EXPECT_DOUBLE_EQ(first.x, 10.0);
    EXPECT_DOUBLE_EQ(first.behind, 12.0);
    EXPECT_DOUBLE_EQ(first.gain, 3.0);
    const Mice& second = std::get<Mice>(level.objects[1]);
    EXPECT_DOUBLE_EQ(second.behind, Mice::default_behind);
    EXPECT_DOUBLE_EQ(second.gain, Mice::default_gain);
}

TEST(Level, MiceErrorsPointAtTheRightLine)
{
    const std::string head = "[level]\nlocation = arena\nlength = 40\n";
    EXPECT_EQ(error_line(head + "[mice]\nbehind = 2\n"), 4);
    EXPECT_EQ(error_line(head + "[mice]\nx = 10\nbehind = 0\n"), 6);
    EXPECT_EQ(error_line(head + "[mice]\nx = 10\ngain = -1\n"), 6);
}

TEST(Level, ParsesTheClownAndHisStages)
{
    const LevelData level = level_from("[level]\nlocation = arena\nlength = 400\n"
                                       "[clown]\nhearts = 2\nreach = 9\n"
                                       "[stage]\nthrows = 8 14,5\nmice = 21\n"
                                       "[stage]\nthrows = 6\nmice = 9\nbehind = 14\n");
    ASSERT_TRUE(level.clown);
    const Clown& clown = *level.clown;
    EXPECT_EQ(clown.hearts, 2);
    EXPECT_DOUBLE_EQ(clown.reach, 9.0);
    EXPECT_DOUBLE_EQ(clown.ahead, Clown::default_ahead);
    ASSERT_EQ(clown.stages.size(), 2u);
    EXPECT_EQ(clown.stages[0].throws, (std::vector<double>{8.0, 14.5}));
    EXPECT_DOUBLE_EQ(clown.stages[0].mice.x, 21.0);
    EXPECT_DOUBLE_EQ(clown.stages[0].mice.behind, Mice::default_behind);
    EXPECT_DOUBLE_EQ(clown.stages[1].mice.behind, 14.0);
    EXPECT_TRUE(level.objects.empty());
}

TEST(Level, ClownErrorsPointAtTheRightLine)
{
    const std::string head = "[level]\nlocation = arena\nlength = 400\n";
    const std::string stage = "[stage]\nthrows = 8\nmice = 9\n";
    EXPECT_EQ(error_line(head + "[clown]\n"), 4);
    EXPECT_EQ(error_line(head + stage), 4);
    EXPECT_EQ(error_line(head + "[clown]\nhearts = 0\n" + stage), 5);
    EXPECT_EQ(error_line(head + "[clown]\n" + stage + "[clown]\n"), 8);
    EXPECT_EQ(error_line(head + "[clown]\n" + stage + "[hoop]\nx = 10\n"), 4);
    EXPECT_EQ(error_line(head + "[clown]\n[stage]\nthrows = 8 8\nmice = 9\n"), 6);
    EXPECT_EQ(error_line(head + "[clown]\n[stage]\nthrows = 8\n"), 5);
}

TEST(Level, PodiumErrorsPointAtTheRightLine)
{
    const std::string head = "[level]\nlocation = arena\nlength = 20\n";
    EXPECT_EQ(error_line(head + "[podium]\nwidth = 2\n"), 4);
    EXPECT_EQ(error_line(head + "[podium]\nx = 10\nwidth = 0\n"), 6);
    EXPECT_EQ(error_line(head + "[podium]\nx = 10\nheight = -1\n"), 6);
    EXPECT_EQ(error_line(head + "[podium]\nx = 19.5\n"), 5);
    EXPECT_EQ(error_line(head + "[podium]\nx = 10\n[podium]\nx = 15\n"), 6);
}

TEST(Level, HoopLookIsKeptOrPickedFromTheSeed)
{
    const LevelData level = level_from("[level]\nlocation = arena\nlength = 50\nseed = 7\n"
                                       "[hoop]\nx = 10\nlook = drum\n"
                                       "[hoop]\nx = 20\nlook = stand\n"
                                       "[hoop]\nx = 30\n"
                                       "[hoop]\nx = 40\nlook = random\n");
    EXPECT_EQ(level.seed, 7u);
    EXPECT_EQ(std::get<Hoop>(level.objects[0]).look, "drum");
    EXPECT_EQ(std::get<Hoop>(level.objects[1]).look, "stand");
    EXPECT_EQ(std::get<Hoop>(level.objects[2]).look, ce::core::circus::pick_hoop_look(7, 2));
    EXPECT_EQ(std::get<Hoop>(level.objects[3]).look, ce::core::circus::pick_hoop_look(7, 3));
}

TEST(Level, RandomLooksRepeatAndTheSeedReshufflesThem)
{
    std::string first;
    std::string again;
    std::string other;
    for (std::size_t i = 0; i < 20; ++i)
    {
        const std::string_view look = ce::core::circus::pick_hoop_look(1, i);
        EXPECT_TRUE(ce::core::circus::is_known_hoop_look(look));
        first += look;
        again += ce::core::circus::pick_hoop_look(1, i);
        other += ce::core::circus::pick_hoop_look(2, i);
    }
    EXPECT_EQ(first, again);
    EXPECT_NE(first, other);
    EXPECT_NE(first.find("stand"), std::string::npos);
    EXPECT_NE(first.find("drum"), std::string::npos);
}

TEST(Level, HoopLookAndSeedErrors)
{
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 50\n[hoop]\nx = 10\nlook = lion\n"),
              6);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 50\nseed = -1\n"), 4);
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 50\nseed = 1,5\n"), 4);
    EXPECT_FALSE(ce::core::circus::is_known_hoop_look("random"));
}

TEST(Level, FeatherIsPlacedByHandOncePerLevel)
{
    const LevelData level = level_from("[level]\nlocation = arena\nlength = 50\n"
                                       "[hoop]\nx = 10\nlook = feather\n[hoop]\nx = 20\n");
    EXPECT_EQ(std::get<Hoop>(level.objects[0]).look, Hoop::feather_look);
    EXPECT_TRUE(ce::core::circus::is_known_hoop_look(Hoop::feather_look));
    for (std::size_t i = 0; i < 64; ++i)
    {
        EXPECT_NE(ce::core::circus::pick_hoop_look(5, i), Hoop::feather_look);
    }
    EXPECT_EQ(error_line("[level]\nlocation = arena\nlength = 50\n"
                         "[hoop]\nx = 10\nlook = feather\n[hoop]\nx = 20\nlook = feather\n"),
              9);
}

TEST(Level, OnlyTheStandHasARing)
{
    const LevelData level = level_from("[level]\nlocation = arena\nlength = 50\n"
                                       "[hoop]\nx = 10\nlook = feather\n"
                                       "[hoop]\nx = 20\nlook = drum\n"
                                       "[hoop]\nx = 30\nlook = stand\n");
    EXPECT_FALSE(std::get<Hoop>(level.objects[0]).has_ring());
    EXPECT_FALSE(std::get<Hoop>(level.objects[1]).has_ring());
    EXPECT_TRUE(std::get<Hoop>(level.objects[2]).has_ring());
}

TEST(Assets, EveryLevelHasOneFeather)
{
    const auto campaign = ce::core::circus::load_campaign(levels_dir / "campaign.txt");
    for (const auto& path : campaign.levels)
    {
        SCOPED_TRACE(path.string());
        const LevelData level = ce::core::circus::load_level(path);
        if (level.clown || level.street())
        {
            continue; // the clown throws whatever he has, the street has food
        }
        int feathers = 0;
        for (const auto& object : level.objects)
        {
            const Hoop* hoop = std::get_if<Hoop>(&object);
            feathers += hoop && hoop->look == Hoop::feather_look ? 1 : 0;
        }
        EXPECT_EQ(feathers, 1);
    }
}

TEST(Level, KnownLocations)
{
    EXPECT_TRUE(ce::core::circus::is_known_location("arena"));
    EXPECT_TRUE(ce::core::circus::is_known_location("street"));
    EXPECT_FALSE(ce::core::circus::is_known_location("Arena"));
    EXPECT_FALSE(ce::core::circus::is_known_location(""));
}

TEST(Campaign, ListsLevelsInOrderRelativeToFolder)
{
    const auto campaign = ce::core::circus::parse_campaign(
        parse_kv("[level]\nfile = a.txt\n[level]\nfile = b.txt\n"), "levels");
    ASSERT_EQ(campaign.levels.size(), 2u);
    EXPECT_EQ(campaign.levels[0], std::filesystem::path{"levels"} / "a.txt");
    EXPECT_EQ(campaign.levels[1], std::filesystem::path{"levels"} / "b.txt");
}

TEST(Campaign, Errors)
{
    EXPECT_THROW(ce::core::circus::parse_campaign(parse_kv("# empty\n"), "."), KvError);
    EXPECT_THROW(ce::core::circus::parse_campaign(parse_kv("[level]\n"), "."), KvError);
    EXPECT_THROW(ce::core::circus::parse_campaign(parse_kv("[stage]\nfile = a.txt\n"), "."),
                 KvError);
}

TEST(Level, LoadErrorNamesTheFile)
{
    const auto path = std::filesystem::temp_directory_path() / "ce_test_level_bad.txt";
    {
        std::ofstream out{path};
        out << "[level]\nlocation = moon\nlength = 10\n";
    }
    try
    {
        ce::core::circus::load_level(path);
        FAIL() << "expected KvError";
    }
    catch (const KvError& error)
    {
        EXPECT_EQ(std::string{error.what()},
                  "ce_test_level_bad.txt, line 2: unknown location 'moon'");
    }
    std::filesystem::remove(path);
}

TEST(Assets, EveryCampaignLevelLoads)
{
    const auto campaign = ce::core::circus::load_campaign(levels_dir / "campaign.txt");
    ASSERT_FALSE(campaign.levels.empty());
    for (const auto& path : campaign.levels)
    {
        SCOPED_TRACE(path.string());
        const LevelData level = ce::core::circus::load_level(path);
        EXPECT_FALSE(level.title.empty());
    }
}

TEST(Assets, FirstLevelHasThreeHoopsAndThePodiumLast)
{
    const LevelData level = ce::core::circus::load_level(levels_dir / "level_01.txt");
    EXPECT_EQ(level.location, "arena");
    ASSERT_EQ(level.objects.size(), 4u);
    double previous = level.start_x;
    for (std::size_t i = 0; i < 3; ++i)
    {
        const Hoop& hoop = std::get<Hoop>(level.objects[i]);
        EXPECT_GT(hoop.x, previous);
        previous = hoop.x;
    }
    const Podium& podium = std::get<Podium>(level.objects[3]);
    EXPECT_GT(podium.left(), previous);
    EXPECT_LE(podium.right(), level.length);
}

TEST(Assets, SecondLevelHasTenHoopsCloserThanTheFirst)
{
    const LevelData first = ce::core::circus::load_level(levels_dir / "level_01.txt");
    const LevelData second = ce::core::circus::load_level(levels_dir / "level_02.txt");
    ASSERT_EQ(second.objects.size(), 11u);
    const double first_gap =
        std::get<Hoop>(first.objects[1]).x - std::get<Hoop>(first.objects[0]).x;
    double previous = second.start_x;
    for (std::size_t i = 0; i < 10; ++i)
    {
        const Hoop& hoop = std::get<Hoop>(second.objects[i]);
        EXPECT_GT(hoop.x, previous);
        if (i > 0)
        {
            EXPECT_LT(hoop.x - previous, first_gap);
        }
        previous = hoop.x;
    }
    const Podium& podium = std::get<Podium>(second.objects[10]);
    EXPECT_GT(podium.left(), previous);
    EXPECT_LE(podium.right(), second.length);
}

TEST(Assets, ThirdLevelIsTheSecondWithSpeedUp)
{
    const LevelData second = ce::core::circus::load_level(levels_dir / "level_02.txt");
    const LevelData third = ce::core::circus::load_level(levels_dir / "level_03.txt");
    EXPECT_DOUBLE_EQ(second.speed_up, 0.0);
    EXPECT_GT(third.speed_up, 0.0);
    ASSERT_EQ(third.objects.size(), second.objects.size());
    for (std::size_t i = 0; i + 1 < third.objects.size(); ++i)
    {
        EXPECT_DOUBLE_EQ(std::get<Hoop>(third.objects[i]).x, std::get<Hoop>(second.objects[i]).x);
    }
}
