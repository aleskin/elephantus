#include "core/time/frame_stats.hpp"

#include <gtest/gtest.h>

using ce::core::FrameMeter;
using ce::core::FrameStats;

TEST(FrameStats, EmptyRunIsAllZero)
{
    const FrameStats stats;
    EXPECT_EQ(stats.count(), 0);
    EXPECT_DOUBLE_EQ(stats.mean(), 0.0);
    EXPECT_DOUBLE_EQ(stats.percentile(0.95), 0.0);
    EXPECT_DOUBLE_EQ(stats.worst(), 0.0);
}

TEST(FrameStats, MeanPercentileAndWorst)
{
    FrameStats stats;
    for (int i = 1; i <= 100; ++i)
    {
        stats.add(i * 0.001);
    }
    EXPECT_EQ(stats.count(), 100);
    EXPECT_NEAR(stats.mean(), 0.0505, 1e-9);
    EXPECT_DOUBLE_EQ(stats.percentile(0.95), 0.095);
    EXPECT_DOUBLE_EQ(stats.percentile(0.0), 0.001);
    EXPECT_DOUBLE_EQ(stats.worst(), 0.100);
}

TEST(FrameMeter, CountsFramesOfEachSecond)
{
    FrameMeter meter;
    EXPECT_EQ(meter.fps(), 0);
    for (int i = 0; i < 50; ++i)
    {
        meter.add(1.0 / 60.0);
    }
    meter.add(0.04);
    for (int i = 0; i < 7; ++i)
    {
        meter.add(1.0 / 60.0);
    }
    EXPECT_EQ(meter.fps(), 0);
    meter.add(1.0 / 60.0);
    EXPECT_EQ(meter.fps(), 59);
    EXPECT_DOUBLE_EQ(meter.worst(), 0.04);
}
