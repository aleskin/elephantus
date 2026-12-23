#include "core/party/progress.hpp"
#include "core/settings/user_files.hpp"

#include <gtest/gtest.h>

#include <filesystem>

using ce::core::KvError;
using ce::core::parse_kv;
using ce::core::Progress;

TEST(Progress, FreshStartHasNothing)
{
    const Progress progress;
    EXPECT_EQ(progress.points, 0);
    EXPECT_EQ(progress.story_step, 0);
    EXPECT_TRUE(progress.unlocked.empty());
    EXPECT_TRUE(progress.bought.empty());
    EXPECT_EQ(ce::core::parse_progress(parse_kv("")), progress);
}

TEST(Progress, PointsOnlyGrow)
{
    Progress progress;
    progress.add_points(30);
    progress.add_points(0);
    progress.add_points(-5);
    progress.add_points(12);
    EXPECT_EQ(progress.points, 42);
}

TEST(Progress, UnlockOnce)
{
    Progress progress;
    progress.unlock("circus");
    progress.unlock("circus");
    progress.unlock("");
    EXPECT_TRUE(progress.is_unlocked("circus"));
    EXPECT_FALSE(progress.is_unlocked("snake"));
    EXPECT_EQ(progress.unlocked.size(), 1U);
}

TEST(Progress, FormatThenParseGivesTheSame)
{
    Progress progress;
    progress.add_points(120);
    progress.unlock("snake");
    progress.unlock("circus");
    progress.bought.emplace("hat");
    progress.story_step = 2;
    const Progress again = ce::core::parse_progress(parse_kv(ce::core::format_progress(progress)));
    EXPECT_EQ(again, progress);
}

TEST(Progress, ListsTakeSpacesAndEmptyItems)
{
    const Progress progress = ce::core::parse_progress(
        parse_kv("[progress]\nunlocked =  circus ,, snake , \npoints = 7,0\n"));
    EXPECT_EQ(progress.points, 7);
    EXPECT_TRUE(progress.is_unlocked("circus"));
    EXPECT_TRUE(progress.is_unlocked("snake"));
    EXPECT_EQ(progress.unlocked.size(), 2U);
}

TEST(Progress, BrokenFileIsAnError)
{
    EXPECT_THROW(ce::core::parse_progress(parse_kv("points = 5\n")), KvError);
    EXPECT_THROW(ce::core::parse_progress(parse_kv("[shop]\npoints = 5\n")), KvError);
    EXPECT_THROW(ce::core::parse_progress(parse_kv("[progress]\npoints = -1\n")), KvError);
    EXPECT_THROW(ce::core::parse_progress(parse_kv("[progress]\npoints = many\n")), KvError);
    EXPECT_THROW(ce::core::parse_progress(parse_kv("[progress]\nstory_step = -2\n")), KvError);
}

TEST(Progress, LoadsWhatWasWrittenAndNothingWithoutAFile)
{
    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() / "elephantus_test_progress";
    std::filesystem::remove_all(dir);
    EXPECT_EQ(ce::core::load_progress(dir / "save.txt"), Progress{});
    Progress progress;
    progress.add_points(55);
    progress.unlock("circus");
    ce::core::write_text_file(dir / "save.txt", ce::core::format_progress(progress));
    EXPECT_EQ(ce::core::load_progress(dir / "save.txt"), progress);
    std::filesystem::remove_all(dir);
}
