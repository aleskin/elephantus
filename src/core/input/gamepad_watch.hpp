#pragma once

#include <string>
#include <vector>

namespace ce::core
{

// A gamepad the system shows. `known` - the game knows where its buttons are (it has a
// button map); an unknown gamepad is seen but its buttons do nothing.
struct PadInfo
{
    std::string name;
    bool known = true;

    bool operator==(const PadInfo&) const = default;
};

// How long a note about a gamepad stays on the screen, seconds.
inline constexpr double gamepad_note_time = 4.0;

// Follows the connected gamepads frame by frame: whether there is one to play with, its name,
// and a short note on the screen when a gamepad comes or goes.
class GamepadWatch
{
public:
    void update(const std::vector<PadInfo>& pads, double dt);

    const std::vector<PadInfo>& pads() const;
    // There is a gamepad the game can play with.
    bool connected() const;
    // The name of that gamepad, "" when there is none.
    std::string name() const;
    // The note for the screen, "" when there is nothing new.
    const std::string& note() const;
    // True once after a gamepad to play with came: the hints switch to its buttons.
    bool take_arrived();

private:
    std::vector<PadInfo> pads_;
    std::string note_;
    double note_left_ = 0.0;
    bool arrived_ = false;
};

} // namespace ce::core
