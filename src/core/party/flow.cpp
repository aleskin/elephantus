#include "core/party/flow.hpp"

#include <stdexcept>
#include <utility>

namespace ce::core
{

MenuInput MenuTracker::next(const MenuButtonsDown& down)
{
    const auto pressed = [&](MenuButton button)
    {
        const auto i = static_cast<std::size_t>(button);
        return down[i] && !previous_[i];
    };
    const MenuInput input{pressed(MenuButton::Up),      pressed(MenuButton::Down),
                          pressed(MenuButton::Left),    pressed(MenuButton::Right),
                          pressed(MenuButton::Confirm), pressed(MenuButton::Back)};
    previous_ = down;
    return input;
}

PartyFlow::PartyFlow(std::vector<MinigameInfo> minigames)
    : minigames_(std::move(minigames))
{
    if (minigames_.empty())
    {
        throw std::invalid_argument("no mini-games to play");
    }
}

Screen PartyFlow::screen() const
{
    return screen_;
}

std::size_t PartyFlow::cursor() const
{
    switch (screen_)
    {
    case Screen::MainMenu:
        return main_cursor_;
    case Screen::Settings:
        return settings_cursor_;
    default:
        return list_cursor_;
    }
}

std::span<const MinigameInfo> PartyFlow::minigames() const
{
    return minigames_;
}

const MinigameInfo& PartyFlow::chosen() const
{
    return minigames_[list_cursor_];
}

void PartyFlow::turn_records(std::size_t step)
{
    for (std::size_t tries = 0; tries < minigames_.size(); ++tries)
    {
        records_cursor_ = (records_cursor_ + step) % minigames_.size();
        if (minigames_[records_cursor_].has_points)
        {
            return;
        }
    }
}

const MinigameInfo& PartyFlow::records_minigame() const
{
    return minigames_[records_cursor_];
}

std::size_t PartyFlow::item_count() const
{
    switch (screen_)
    {
    case Screen::MainMenu:
        return main_menu_items.size();
    case Screen::Settings:
        return settings_items.size();
    default:
        return minigames_.size();
    }
}

int PartyFlow::take_language_step()
{
    return std::exchange(language_step_, 0);
}

void PartyFlow::input(const MenuInput& input)
{
    if (screen_ == Screen::MainMenu || screen_ == Screen::MinigameList ||
        screen_ == Screen::Settings)
    {
        std::size_t& cursor = screen_ == Screen::MainMenu   ? main_cursor_
                              : screen_ == Screen::Settings ? settings_cursor_
                                                            : list_cursor_;
        const std::size_t count = item_count();
        if (input.up)
        {
            cursor = (cursor + count - 1) % count;
        }
        if (input.down)
        {
            cursor = (cursor + 1) % count;
        }
    }

    switch (screen_)
    {
    case Screen::Title:
        if (input.confirm)
        {
            screen_ = Screen::MainMenu;
        }
        break;
    case Screen::MainMenu:
        if (input.confirm)
        {
            switch (main_menu_items[main_cursor_])
            {
            case MainMenuItem::Minigames:
                screen_ = Screen::MinigameList;
                break;
            case MainMenuItem::Records:
                screen_ = Screen::HighScores;
                records_back_ = Screen::MainMenu;
                break;
            case MainMenuItem::Settings:
                screen_ = Screen::Settings;
                break;
            case MainMenuItem::Credits:
                screen_ = Screen::Credits;
                break;
            case MainMenuItem::Quit:
                screen_ = Screen::Quit;
                break;
            }
        }
        else if (input.back)
        {
            screen_ = Screen::Title;
        }
        break;
    case Screen::MinigameList:
        if (input.confirm)
        {
            screen_ = Screen::Minigame;
        }
        else if (input.back)
        {
            screen_ = Screen::MainMenu;
        }
        break;
    case Screen::Settings:
        if (input.back)
        {
            screen_ = Screen::MainMenu;
        }
        else if (settings_items[settings_cursor_] == SettingsItem::Controls)
        {
            if (input.confirm)
            {
                screen_ = Screen::Controls;
            }
        }
        else if (input.confirm || input.right)
        {
            ++language_step_;
        }
        else if (input.left)
        {
            --language_step_;
        }
        break;
    case Screen::Controls:
        if (input.back)
        {
            screen_ = Screen::Settings;
        }
        break;
    case Screen::HighScores:
        if (input.left)
        {
            turn_records(minigames_.size() - 1);
        }
        if (input.right)
        {
            turn_records(1);
        }
        if (input.confirm || input.back)
        {
            screen_ = records_back_;
        }
        break;
    case Screen::Credits:
        if (input.confirm || input.back)
        {
            screen_ = Screen::MainMenu;
        }
        break;
    case Screen::Result:
        if (result_new_record_ && (input.confirm || input.back))
        {
            screen_ = Screen::NameEntry;
        }
        else if (input.confirm)
        {
            screen_ = Screen::Minigame;
        }
        else if (input.back)
        {
            screen_ = Screen::MinigameList;
        }
        break;
    case Screen::Minigame:
    case Screen::NameEntry:
    case Screen::Quit:
        break;
    }
}

void PartyFlow::minigame_over(bool new_record)
{
    if (screen_ == Screen::Minigame)
    {
        screen_ = new_record ? Screen::NameEntry : Screen::MinigameList;
    }
}

void PartyFlow::minigame_finished(bool new_record)
{
    if (screen_ == Screen::Minigame)
    {
        screen_ = Screen::Result;
        result_new_record_ = new_record;
    }
}

void PartyFlow::name_entered()
{
    if (screen_ == Screen::NameEntry)
    {
        screen_ = Screen::HighScores;
        records_cursor_ = list_cursor_;
        records_back_ = Screen::MinigameList;
    }
}

} // namespace ce::core
