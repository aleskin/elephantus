#include "core/party/records.hpp"
#include "core/settings/user_files.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

using ce::core::KvError;
using ce::core::parse_kv;
using ce::core::RecordEntry;
using ce::core::Records;

TEST(Records, EmptyTableHasNoRecord)
{
    const Records records;
    EXPECT_EQ(records.best("circus"), 0);
    EXPECT_EQ(records.top("circus"), nullptr);
    EXPECT_TRUE(records.table("circus").empty());
    EXPECT_FALSE(records.qualifies("circus", 0));
    EXPECT_TRUE(records.qualifies("circus", 1));
}

TEST(Records, BestFirstAndEqualPointsGoBelowTheOlder)
{
    Records records;
    EXPECT_EQ(records.add("circus", "ПАПА", 10), 0U);
    EXPECT_EQ(records.add("circus", "ПОЛИНА", 20), 0U);
    EXPECT_EQ(records.add("circus", "МАМА", 10), 2U);
    EXPECT_EQ(records.add("circus", "ZERO", 0), std::nullopt);
    const std::vector<RecordEntry> expected = {{"ПОЛИНА", 20}, {"ПАПА", 10}, {"МАМА", 10}};
    EXPECT_TRUE(std::ranges::equal(records.table("circus"), expected));
    EXPECT_EQ(records.best("circus"), 20);
    EXPECT_EQ(records.top("circus")->name, "ПОЛИНА");
    EXPECT_EQ(records.best("ball"), 0);
}

TEST(Records, PlaceIsZeroOnlyForANewBest)
{
    Records records;
    EXPECT_EQ(records.place("circus", 5), 0U);
    records.add("circus", "ПАПА", 30);
    records.add("circus", "ПОЛИНА", 20);
    EXPECT_EQ(records.place("circus", 31), 0U);
    EXPECT_EQ(records.place("circus", 30), 1U);
    EXPECT_EQ(records.place("circus", 25), 1U);
    EXPECT_EQ(records.place("circus", 10), 2U);
}

TEST(Records, KeepsOnlyTheTenBest)
{
    Records records;
    for (int points = 10; points <= 100; points += 10)
    {
        records.add("circus", "P" + std::to_string(points), points);
    }
    EXPECT_EQ(records.table("circus").size(), ce::core::max_records);
    EXPECT_FALSE(records.qualifies("circus", 10));
    EXPECT_FALSE(records.add("circus", "LOW", 10).has_value());
    EXPECT_TRUE(records.qualifies("circus", 11));
    EXPECT_EQ(records.add("circus", "NEW", 55), 5U);
    EXPECT_EQ(records.table("circus").size(), ce::core::max_records);
    EXPECT_EQ(records.table("circus").back().points, 20);
}

TEST(Records, FormatThenParseGivesTheSame)
{
    Records records;
    records.add("circus", "ПОЛИНА", 15);
    records.add("circus", "ПАПА", 15);
    records.add("ball", "ABC", 3);
    const Records read = ce::core::parse_records(parse_kv(ce::core::format_records(records)));
    EXPECT_EQ(read.all(), records.all());
}

TEST(Records, OldFileWithOnlyTheBestPointsIsKept)
{
    const Records read = ce::core::parse_records(parse_kv("[circus]\nbest = 85\n"));
    ASSERT_EQ(read.table("circus").size(), 1U);
    EXPECT_EQ(read.top("circus")->name, ce::core::unknown_record_name);
    EXPECT_EQ(read.best("circus"), 85);
}

TEST(Records, BrokenFileIsAnError)
{
    EXPECT_THROW(ce::core::parse_records(parse_kv("best = 5\n")), KvError);
    EXPECT_THROW(ce::core::parse_records(parse_kv("[circus]\n")), KvError);
    EXPECT_THROW(ce::core::parse_records(parse_kv("[circus]\nbest = -1\n")), KvError);
    EXPECT_THROW(ce::core::parse_records(parse_kv("[circus]\nbest = many\n")), KvError);
    EXPECT_THROW(ce::core::parse_records(parse_kv("[circus]\nname = ПАПА\n")), KvError);
    EXPECT_THROW(ce::core::parse_records(parse_kv("[circus]\npoints = 5\n")), KvError);
    EXPECT_THROW(ce::core::parse_records(parse_kv("[circus]\nname = ПАПА\npoints = -5\n")),
                 KvError);
}

TEST(Records, LoadsWhatWasWrittenAndNothingWithoutAFile)
{
    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() / "elephantus_test_records";
    std::filesystem::remove_all(dir);
    EXPECT_TRUE(ce::core::load_records(dir / "records.txt").all().empty());
    Records records;
    records.add("circus", "ПАПА", 20);
    ce::core::write_text_file(dir / "records.txt", ce::core::format_records(records));
    EXPECT_EQ(ce::core::load_records(dir / "records.txt").best("circus"), 20);
    std::filesystem::remove_all(dir);
}

TEST(Records, BrokenFileIsPutAsideNotLost)
{
    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() / "elephantus_test_records_broken";
    std::filesystem::remove_all(dir);
    ce::core::write_text_file(dir / "records.txt", "[circus]\npoints = many\n");
    EXPECT_THROW(ce::core::load_records(dir / "records.txt"), KvError);
    ce::core::put_aside(dir / "records.txt");
    EXPECT_FALSE(std::filesystem::exists(dir / "records.txt"));
    EXPECT_TRUE(std::filesystem::exists(dir / "records.txt.broken"));
    ce::core::put_aside(dir / "records.txt"); // nothing there: no harm
    std::filesystem::remove_all(dir);
}
