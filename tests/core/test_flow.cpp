#include "core/party/flow.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

using ce::core::main_menu_items;
using ce::core::MainMenuItem;
using ce::core::MenuButton;
using ce::core::MenuButtonsDown;
using ce::core::MenuInput;
using ce::core::MenuTracker;
using ce::core::MinigameInfo;
using ce::core::PartyFlow;
using ce::core::Screen;
using ce::core::settings_items;
using ce::core::SettingsItem;

namespace
{

std::vector<MinigameInfo> two_games()
{
    return {MinigameInfo{"circus"}, MinigameInfo{"other"}};
}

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

MenuInput back()
{
    MenuInput input;
    input.back = true;
    return input;
}

} // namespace

TEST(PartyFlow, NeedsAtLeastOneMinigame)
{
    EXPECT_THROW(PartyFlow{{}}, std::invalid_argument);
}

TEST(PartyFlow, StartsOnTitleAndAGoesToMainMenu)
{
    PartyFlow flow{two_games()};
    EXPECT_EQ(flow.screen(), Screen::Title);
    flow.input(back());
    EXPECT_EQ(flow.screen(), Screen::Title);
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::MainMenu);
    EXPECT_EQ(main_menu_items[flow.cursor()], MainMenuItem::Minigames);
}

TEST(PartyFlow, MainMenuToListAndBack)
{
    PartyFlow flow{two_games()};
    flow.input(confirm());
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::MinigameList);
    flow.input(back());
    EXPECT_EQ(flow.screen(), Screen::MainMenu);
    flow.input(back());
    EXPECT_EQ(flow.screen(), Screen::Title);
}

TEST(PartyFlow, QuitFromMainMenu)
{
    PartyFlow flow{two_games()};
    flow.input(confirm());
    flow.input(up());
    EXPECT_EQ(main_menu_items[flow.cursor()], MainMenuItem::Quit);
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::Quit);
}

TEST(PartyFlow, SettingsAndBack)
{
    PartyFlow flow{two_games()};
    flow.input(confirm());
    flow.input(down());
    flow.input(down());
    EXPECT_EQ(main_menu_items[flow.cursor()], MainMenuItem::Settings);
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::Settings);
    EXPECT_EQ(settings_items[flow.cursor()], SettingsItem::Controls);
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::Controls);
    flow.input(confirm());
    flow.input(down());
    EXPECT_EQ(flow.screen(), Screen::Controls);
    flow.input(back());
    EXPECT_EQ(flow.screen(), Screen::Settings);
    flow.input(back());
    EXPECT_EQ(flow.screen(), Screen::MainMenu);
    EXPECT_EQ(main_menu_items[flow.cursor()], MainMenuItem::Settings);
}

TEST(PartyFlow, SettingsStepTheLanguage)
{
    PartyFlow flow{two_games()};
    flow.input(confirm());
    flow.input(down());
    flow.input(down());
    flow.input(confirm());
    EXPECT_EQ(flow.take_language_step(), 0);
    MenuInput right;
    right.right = true;
    flow.input(right);
    EXPECT_EQ(flow.take_language_step(), 0);
    flow.input(down());
    EXPECT_EQ(settings_items[flow.cursor()], SettingsItem::Language);
    flow.input(confirm());
    flow.input(right);
    EXPECT_EQ(flow.take_language_step(), 2);
    EXPECT_EQ(flow.take_language_step(), 0);
    MenuInput left;
    left.left = true;
    flow.input(left);
    EXPECT_EQ(flow.take_language_step(), -1);
    EXPECT_EQ(flow.screen(), Screen::Settings);
    flow.input(down());
    EXPECT_EQ(settings_items[flow.cursor()], SettingsItem::Controls);
}

TEST(PartyFlow, CreditsAndBack)
{
    PartyFlow flow{two_games()};
    flow.input(confirm());
    flow.input(up());
    flow.input(up());
    EXPECT_EQ(main_menu_items[flow.cursor()], MainMenuItem::Credits);
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::Credits);
    flow.input(down());
    EXPECT_EQ(flow.screen(), Screen::Credits);
    flow.input(back());
    EXPECT_EQ(flow.screen(), Screen::MainMenu);
    EXPECT_EQ(main_menu_items[flow.cursor()], MainMenuItem::Credits);
    flow.input(confirm());
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::MainMenu);
}

TEST(PartyFlow, CursorWrapsAround)
{
    PartyFlow flow{two_games()};
    flow.input(confirm());
    flow.input(confirm());
    EXPECT_EQ(flow.cursor(), 0U);
    flow.input(up());
    EXPECT_EQ(flow.cursor(), 1U);
    flow.input(down());
    EXPECT_EQ(flow.cursor(), 0U);
}

TEST(PartyFlow, ChooseMinigamePlayAndComeBackToList)
{
    PartyFlow flow{two_games()};
    flow.input(confirm());
    flow.input(confirm());
    flow.input(down());
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::Minigame);
    EXPECT_EQ(flow.chosen().id, "other");
    flow.input(back());
    EXPECT_EQ(flow.screen(), Screen::Minigame);
    flow.minigame_over();
    EXPECT_EQ(flow.screen(), Screen::MinigameList);
    EXPECT_EQ(flow.cursor(), 1U);
}

TEST(PartyFlow, MinigameOverOutsideAMinigameChangesNothing)
{
    PartyFlow flow{two_games()};
    flow.minigame_over();
    EXPECT_EQ(flow.screen(), Screen::Title);
}

TEST(PartyFlow, NewRecordAsksForTheNameShowsTheRecordsThenGoesToTheList)
{
    PartyFlow flow{two_games()};
    flow.input(confirm());
    flow.input(confirm());
    flow.input(confirm());
    flow.name_entered();
    EXPECT_EQ(flow.screen(), Screen::Minigame);
    flow.minigame_over(true);
    EXPECT_EQ(flow.screen(), Screen::NameEntry);
    flow.input(back());
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::NameEntry);
    flow.name_entered();
    EXPECT_EQ(flow.screen(), Screen::HighScores);
    EXPECT_EQ(flow.records_minigame().id, "circus");
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::MinigameList);
}

TEST(PartyFlow, ResultScreenPlaysAgainOrGoesToTheList)
{
    PartyFlow flow{two_games()};
    flow.input(confirm());
    flow.input(confirm());
    flow.input(down());
    flow.input(confirm());
    flow.minigame_finished();
    EXPECT_EQ(flow.screen(), Screen::Result);
    flow.input(up());
    EXPECT_EQ(flow.screen(), Screen::Result);
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::Minigame);
    EXPECT_EQ(flow.chosen().id, "other");
    flow.minigame_finished();
    flow.input(back());
    EXPECT_EQ(flow.screen(), Screen::MinigameList);
    EXPECT_EQ(flow.cursor(), 1U);
}

TEST(PartyFlow, ResultScreenWithANewRecordAsksForTheName)
{
    for (const MenuInput& input : {confirm(), back()})
    {
        PartyFlow flow{two_games()};
        flow.input(confirm());
        flow.input(confirm());
        flow.input(confirm());
        flow.minigame_finished(true);
        EXPECT_EQ(flow.screen(), Screen::Result);
        flow.input(input);
        EXPECT_EQ(flow.screen(), Screen::NameEntry);
        flow.name_entered();
        EXPECT_EQ(flow.screen(), Screen::HighScores);
    }
}

TEST(PartyFlow, MinigameFinishedOutsideAMinigameChangesNothing)
{
    PartyFlow flow{two_games()};
    flow.minigame_finished(true);
    EXPECT_EQ(flow.screen(), Screen::Title);
}

TEST(PartyFlow, RecordsFromMainMenuAndBack)
{
    PartyFlow flow{two_games()};
    flow.input(confirm());
    flow.input(down());
    EXPECT_EQ(main_menu_items[flow.cursor()], MainMenuItem::Records);
    flow.input(confirm());
    EXPECT_EQ(flow.screen(), Screen::HighScores);
    EXPECT_EQ(flow.records_minigame().id, "circus");
    MenuInput right;
    right.right = true;
    flow.input(right);
    EXPECT_EQ(flow.records_minigame().id, "other");
    flow.input(right);
    EXPECT_EQ(flow.records_minigame().id, "circus");
    flow.input(back());
    EXPECT_EQ(flow.screen(), Screen::MainMenu);
    EXPECT_EQ(main_menu_items[flow.cursor()], MainMenuItem::Records);
}

TEST(MenuTracker, PressedOnlyInTheFirstFrame)
{
    MenuTracker tracker;
    MenuButtonsDown down{};
    down[static_cast<std::size_t>(MenuButton::Confirm)] = true;
    EXPECT_TRUE(tracker.next(down).confirm);
    EXPECT_FALSE(tracker.next(down).confirm);
    down = {};
    EXPECT_FALSE(tracker.next(down).confirm);
    down[static_cast<std::size_t>(MenuButton::Up)] = true;
    const MenuInput input = tracker.next(down);
    EXPECT_TRUE(input.up);
    EXPECT_FALSE(input.down);
}

TEST(PartyFlow, AGameWithoutPointsHasNoRecordsPage)
{
    MinigameInfo chase{"chase"};
    chase.has_points = false;
    PartyFlow flow{{MinigameInfo{"circus"}, chase, MinigameInfo{"other"}}};
    flow.input(confirm());
    flow.input(down());
    flow.input(confirm());
    ASSERT_EQ(flow.screen(), Screen::HighScores);
    MenuInput right;
    right.right = true;
    flow.input(right);
    EXPECT_EQ(flow.records_minigame().id, "other");
    MenuInput left;
    left.left = true;
    flow.input(left);
    EXPECT_EQ(flow.records_minigame().id, "circus");
}
