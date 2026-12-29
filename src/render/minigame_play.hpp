#pragma once

#include "core/input/controls.hpp"
#include "core/party/minigame.hpp"
#include "sound/cue.hpp"

#include <string>
#include <vector>

namespace ce::render
{

// A running mini-game together with its look. Every mini-game has one in
// render/minigames/<id>/.
class MinigamePlay
{
public:
    MinigamePlay() = default;
    MinigamePlay(const MinigamePlay&) = delete;
    MinigamePlay& operator=(const MinigamePlay&) = delete;
    virtual ~MinigamePlay() = default;

    virtual core::Minigame& game() = 0;
    // The whole frame, between BeginDrawing/EndDrawing or into a render texture. `labels`
    // are the keys or gamepad buttons of the game buttons, for the hints. `alpha` - how far
    // the time is between the last logic step and the next one (FixedStep::alpha), so the
    // picture moves evenly; 1 draws the last step as it is.
    virtual void draw(const core::ButtonLabels& labels, double alpha) const = 0;
    // The sounds for what happened since the last call.
    virtual std::vector<sound::Cue> take_cues() = 0;
    // The music to play now: assets/sounds/music/<name>.ogg, empty - silence.
    virtual std::string music() const = 0;
};

} // namespace ce::render
