#include "core/party/name_entry.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <string>

using ce::core::MenuInput;
using ce::core::NameEntry;

namespace
{

MenuInput up()
{
    MenuInput input;
    input.up = true;
    return input;
}

MenuInput down()
{
    MenuInput input;
    input.down = true;
    return input;
}

MenuInput confirm()
{
    MenuInput input;
    input.confirm = true;
    return input;
}

MenuInput right()
{
    MenuInput input;
    input.right = true;
    return input;
}

MenuInput back()
{
    MenuInput input;
    input.back = true;
    return input;
}

} // namespace

TEST(NameEntry, StartsEmptyOnTheFirstLetter)
{
    const NameEntry entry;
    EXPECT_TRUE(entry.letters().empty());
    EXPECT_EQ(entry.picked(), std::optional<char32_t>{U'A'});
    EXPECT_FALSE(entry.done());
}

TEST(NameEntry, UpAndDownGoThroughTheLettersAndWrap)
{
    NameEntry entry;
    entry.input(up());
    EXPECT_EQ(entry.picked(), std::optional<char32_t>{U'B'});
    entry.input(down());
    entry.input(down());
    EXPECT_EQ(entry.picked(), std::optional<char32_t>{U'9'});
    entry.input(up());
    EXPECT_EQ(entry.picked(), std::optional<char32_t>{U'A'});
}

TEST(NameEntry, PickerWritesANameAndOkAppearsAfterThreeLetters)
{
    NameEntry entry;
    entry.input(confirm());
    entry.input(up());
    entry.input(right());
    entry.input(confirm());
    EXPECT_EQ(entry.name(), "ABB");
    entry.input(down());
    entry.input(down());
    EXPECT_EQ(entry.picked(), std::nullopt);
    entry.input(confirm());
    EXPECT_TRUE(entry.done());
    EXPECT_EQ(entry.name(), "ABB");
}

TEST(NameEntry, NoOkBeforeThreeLetters)
{
    NameEntry entry;
    entry.input(confirm());
    entry.input(confirm());
    entry.input(down());
    EXPECT_EQ(entry.picked(), std::optional<char32_t>{U'9'});
    entry.finish();
    EXPECT_FALSE(entry.done());
}

TEST(NameEntry, TypingDoesNotJumpToOk)
{
    NameEntry entry;
    entry.type(U'p');
    entry.type(U'a');
    entry.type(U'p');
    EXPECT_EQ(entry.picked(), std::optional<char32_t>{U'P'});
    entry.type(U'a');
    entry.type(U's');
    EXPECT_EQ(entry.name(), "PAPAS");
    EXPECT_EQ(entry.picked(), std::optional<char32_t>{U'S'});
    EXPECT_FALSE(entry.done());
    entry.finish();
    EXPECT_TRUE(entry.done());
}

TEST(NameEntry, BackAndLeftErase)
{
    NameEntry entry;
    entry.type(U'p');
    entry.type(U'a');
    entry.type(U'p');
    entry.input(back());
    EXPECT_EQ(entry.name(), "PA");
    EXPECT_EQ(entry.picked(), std::optional<char32_t>{U'P'});
    MenuInput left;
    left.left = true;
    entry.input(left);
    entry.input(left);
    entry.input(left);
    EXPECT_TRUE(entry.letters().empty());
}

TEST(NameEntry, TypingMakesCapitalsAndSkipsOtherCharacters)
{
    NameEntry entry;
    entry.type(U'p');
    entry.type(U'ё');
    entry.type(U'П');
    entry.type(U' ');
    entry.type(U'!');
    entry.type(U'o');
    entry.type(U'7');
    EXPECT_EQ(entry.name(), "PO7");
    entry.finish();
    EXPECT_TRUE(entry.done());
    entry.type(U'x');
    entry.input(back());
    EXPECT_EQ(entry.name(), "PO7");
}

TEST(NameEntry, SixLettersAtMostThenOnlyOk)
{
    NameEntry entry;
    for (const char32_t c : std::u32string{U"POLINAB"})
    {
        entry.type(c);
    }
    EXPECT_EQ(entry.name(), "POLINA");
    entry.input(up());
    EXPECT_EQ(entry.picked(), std::nullopt);
    entry.input(confirm());
    EXPECT_TRUE(entry.done());
}

TEST(NameEntry, PickerAfterTheSixthLetterLandsOnOk)
{
    NameEntry entry;
    for (int i = 0; i < 6; ++i)
    {
        entry.input(confirm());
    }
    EXPECT_EQ(entry.name(), "AAAAAA");
    EXPECT_EQ(entry.picked(), std::nullopt);
    entry.input(confirm());
    EXPECT_TRUE(entry.done());
}

TEST(NameEntry, Utf8)
{
    EXPECT_EQ(ce::core::to_utf8(U"Aя€😀"), "Aя€😀");
}
