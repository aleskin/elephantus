#include "core/input/gamepad_watch.hpp"

#include <gtest/gtest.h>

#include <vector>

using ce::core::gamepad_note_time;
using ce::core::GamepadWatch;
using ce::core::PadInfo;

namespace
{

const PadInfo gp43{"GP-43", true};
const PadInfo stranger{"Strange Pad", false};

} // namespace

TEST(GamepadWatch, NothingConnectedSaysNothing)
{
    GamepadWatch watch;
    watch.update({}, 0.016);
    EXPECT_FALSE(watch.connected());
    EXPECT_EQ(watch.name(), "");
    EXPECT_EQ(watch.note(), "");
    EXPECT_FALSE(watch.take_arrived());
}

TEST(GamepadWatch, NewGamepadIsNamedAndOfferedOnce)
{
    GamepadWatch watch;
    watch.update({gp43}, 0.016);
    EXPECT_TRUE(watch.connected());
    EXPECT_EQ(watch.name(), "GP-43");
    EXPECT_NE(watch.note().find("GP-43"), std::string::npos);
    EXPECT_NE(watch.note().find("подключён"), std::string::npos);
    EXPECT_TRUE(watch.take_arrived());
    EXPECT_FALSE(watch.take_arrived());
}

TEST(GamepadWatch, NoteGoesAwayAfterAWhile)
{
    GamepadWatch watch;
    watch.update({gp43}, 0.016);
    watch.update({gp43}, gamepad_note_time / 2);
    EXPECT_NE(watch.note(), "");
    watch.update({gp43}, gamepad_note_time);
    EXPECT_EQ(watch.note(), "");
}

TEST(GamepadWatch, UnknownGamepadIsSeenButNotPlayable)
{
    GamepadWatch watch;
    watch.update({stranger}, 0.016);
    EXPECT_FALSE(watch.connected());
    EXPECT_EQ(watch.name(), "");
    EXPECT_NE(watch.note().find("не знает"), std::string::npos);
    EXPECT_FALSE(watch.take_arrived());
}

TEST(GamepadWatch, UnpluggedGamepadIsReported)
{
    GamepadWatch watch;
    watch.update({gp43}, 0.016);
    watch.take_arrived();
    watch.update({}, 0.016);
    EXPECT_FALSE(watch.connected());
    EXPECT_NE(watch.note().find("отключён"), std::string::npos);
    EXPECT_FALSE(watch.take_arrived());
}

TEST(GamepadWatch, KnownGamepadWinsOverUnknownOne)
{
    GamepadWatch watch;
    watch.update({stranger, gp43}, 0.016);
    EXPECT_TRUE(watch.connected());
    EXPECT_EQ(watch.name(), "GP-43");
    EXPECT_NE(watch.note().find("подключён"), std::string::npos);
}
