#include "core/input/gamepad_watch.hpp"

#include <algorithm>
#include <utility>

namespace ce::core
{

namespace
{

bool has(const std::vector<PadInfo>& pads, const PadInfo& pad)
{
    return std::ranges::find(pads, pad) != pads.end();
}

} // namespace

void GamepadWatch::update(const std::vector<PadInfo>& pads, double dt)
{
    note_left_ -= dt;
    if (note_left_ <= 0.0)
    {
        note_.clear();
    }
    if (pads == pads_)
    {
        return;
    }
    std::string note;
    for (const PadInfo& pad : pads_)
    {
        if (!has(pads, pad))
        {
            note = "Джойстик «" + pad.name + "» отключён";
        }
    }
    for (const PadInfo& pad : pads)
    {
        if (has(pads_, pad))
        {
            continue;
        }
        if (pad.known)
        {
            note = "Джойстик «" + pad.name + "» подключён — можно играть на нём";
            arrived_ = true;
            break;
        }
        note = "Джойстик «" + pad.name + "» найден, но игра не знает его кнопок";
    }
    pads_ = pads;
    if (!note.empty())
    {
        note_ = std::move(note);
        note_left_ = gamepad_note_time;
    }
}

const std::vector<PadInfo>& GamepadWatch::pads() const
{
    return pads_;
}

bool GamepadWatch::connected() const
{
    return std::ranges::any_of(pads_,
                               [](const PadInfo& pad)
                               {
                                   return pad.known;
                               });
}

std::string GamepadWatch::name() const
{
    for (const PadInfo& pad : pads_)
    {
        if (pad.known)
        {
            return pad.name;
        }
    }
    return {};
}

const std::string& GamepadWatch::note() const
{
    return note_;
}

bool GamepadWatch::take_arrived()
{
    return std::exchange(arrived_, false);
}

} // namespace ce::core
