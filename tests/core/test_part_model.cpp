#include "core/art/part_model.hpp"
#include "core/text/kv_file.hpp"

#include <gtest/gtest.h>

#include <string>

using ce::core::KvError;
using ce::core::parse_kv;
using ce::core::PartModel;
using ce::core::PartShape;
using ce::core::read_part_model;

namespace
{

int error_line(const std::string& text)
{
    try
    {
        read_part_model(parse_kv(text));
    }
    catch (const KvError& error)
    {
        return error.line();
    }
    return -1;
}

} // namespace

TEST(PartModel, EmptyFileIsAnEmptyModel)
{
    EXPECT_TRUE(read_part_model(parse_kv("# nothing yet\n")).parts.empty());
}

TEST(PartModel, ReadsEveryKey)
{
    const PartModel model = read_part_model(parse_kv("[part]\n"
                                                     "name = body\n"
                                                     "shape = sphere\n"
                                                     "width = 1,6\n"
                                                     "height = 1\n"
                                                     "depth = 0.9\n"
                                                     "x = 0.1\n"
                                                     "y = 0.9\n"
                                                     "z = -0.2\n"
                                                     "turn_x = 10\n"
                                                     "turn_y = 20\n"
                                                     "turn_z = 30\n"
                                                     "color = 150 160 170\n"));
    ASSERT_EQ(model.parts.size(), 1U);
    const ce::core::Part& body = model.parts[0];
    EXPECT_EQ(body.name, "body");
    EXPECT_EQ(body.parent, -1);
    EXPECT_EQ(body.shape, PartShape::Sphere);
    EXPECT_DOUBLE_EQ(body.size.x, 1.6);
    EXPECT_DOUBLE_EQ(body.size.y, 1.0);
    EXPECT_DOUBLE_EQ(body.size.z, 0.9);
    EXPECT_DOUBLE_EQ(body.place.x, 0.1);
    EXPECT_DOUBLE_EQ(body.place.y, 0.9);
    EXPECT_DOUBLE_EQ(body.place.z, -0.2);
    EXPECT_DOUBLE_EQ(body.turn.x, 10.0);
    EXPECT_DOUBLE_EQ(body.turn.y, 20.0);
    EXPECT_DOUBLE_EQ(body.turn.z, 30.0);
    EXPECT_EQ(body.color.r, 150);
    EXPECT_EQ(body.color.g, 160);
    EXPECT_EQ(body.color.b, 170);
}

TEST(PartModel, MissingKeysMeanAGreyUnitBoxAtTheParent)
{
    const PartModel model = read_part_model(parse_kv("[part]\nname = block\n"));
    const ce::core::Part& block = model.parts.at(0);
    EXPECT_EQ(block.shape, PartShape::Box);
    EXPECT_DOUBLE_EQ(block.size.x, 1.0);
    EXPECT_DOUBLE_EQ(block.place.y, 0.0);
    EXPECT_DOUBLE_EQ(block.turn.z, 0.0);
    EXPECT_EQ(block.color.r, block.color.g);
}

TEST(PartModel, PartsHangOnPartsAbove)
{
    const PartModel model = read_part_model(parse_kv("[part]\nname = body\n"
                                                     "[part]\nname = head\nparent = body\n"
                                                     "[part]\nname = trunk\nparent = head\n"
                                                     "shape = cone\n"
                                                     "[part]\nname = tail\nparent =\n"));
    ASSERT_EQ(model.parts.size(), 4U);
    EXPECT_EQ(model.parts[1].parent, model.find("body"));
    EXPECT_EQ(model.parts[2].parent, model.find("head"));
    EXPECT_EQ(model.parts[2].shape, PartShape::Cone);
    EXPECT_EQ(model.parts[3].parent, -1);
    EXPECT_EQ(model.find("leg"), -1);
}

TEST(PartModel, MistakesNameTheLine)
{
    EXPECT_EQ(error_line("[part]\nname = a\nwidht = 2\n"), 3);
    EXPECT_EQ(error_line("[part]\nname = a\nshape = star\n"), 3);
    EXPECT_EQ(error_line("[part]\nname = a\n[part]\nname = a\n"), 4);
    EXPECT_EQ(error_line("[part]\nname = a\nparent = b\n[part]\nname = b\n"), 3);
    EXPECT_EQ(error_line("[part]\nname = a\nparent = a\n"), 3);
    EXPECT_EQ(error_line("[part]\nname = a\nheight = 0\n"), 3);
    EXPECT_EQ(error_line("[part]\nname = a\ncolor = 1 2\n"), 3);
    EXPECT_EQ(error_line("[part]\nname = a\ncolor = 1 2 300\n"), 3);
    EXPECT_EQ(error_line("[part]\nname = a\ncolor = 1 2 3 4\n"), 3);
    EXPECT_EQ(error_line("[part]\nname = a\nx = far\n"), 3);
    EXPECT_EQ(error_line("[parts]\nname = a\n"), 1);
    EXPECT_EQ(error_line("name = a\n"), 0);
    EXPECT_EQ(error_line("[part]\nshape = box\n"), 1);
}

TEST(PartModel, TheElephantFileReads)
{
    const PartModel model = read_part_model(
        ce::core::load_kv_file(std::string{CE_ASSETS_DIR} + "/models/elephant.parts.txt"));
    EXPECT_GE(model.find("body"), 0);
    EXPECT_GE(model.find("head"), 0);
    EXPECT_GE(model.find("trunk_tip"), 0);
}
