#include "core/settings/model_fit.hpp"
#include "core/text/kv_file.hpp"

#include <gtest/gtest.h>

using ce::core::KvError;
using ce::core::parse_kv;
using ce::core::read_model_fit;

TEST(ModelFit, EmptyFileKeepsTheModelAsItIs)
{
    const ce::core::ModelFit fit = read_model_fit(parse_kv(""));
    EXPECT_DOUBLE_EQ(fit.scale, 1.0);
    EXPECT_DOUBLE_EQ(fit.turn, 0.0);
    EXPECT_DOUBLE_EQ(fit.x, 0.0);
    EXPECT_DOUBLE_EQ(fit.y, 0.0);
    EXPECT_DOUBLE_EQ(fit.z, 0.0);
}

TEST(ModelFit, ReadsEveryKey)
{
    const ce::core::ModelFit fit = read_model_fit(
        parse_kv("# elephant\nscale = 0,5\nturn = 90\nx = 0.1\ny = -0.2\nz = 0.3\n"));
    EXPECT_DOUBLE_EQ(fit.scale, 0.5);
    EXPECT_DOUBLE_EQ(fit.turn, 90.0);
    EXPECT_DOUBLE_EQ(fit.x, 0.1);
    EXPECT_DOUBLE_EQ(fit.y, -0.2);
    EXPECT_DOUBLE_EQ(fit.z, 0.3);
}

TEST(ModelFit, TyposAreErrors)
{
    EXPECT_THROW(read_model_fit(parse_kv("scal = 2\n")), KvError);
    EXPECT_THROW(read_model_fit(parse_kv("[model]\nscale = 2\n")), KvError);
    EXPECT_THROW(read_model_fit(parse_kv("scale = big\n")), KvError);
    EXPECT_THROW(read_model_fit(parse_kv("scale = 0\n")), KvError);
}
