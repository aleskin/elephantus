#pragma once

namespace ce::core
{

// Logic runs in equal steps whatever the frame rate, so the same presses always give
// the same game. Collects real frame time and says how many logic steps to run.
class FixedStep
{
public:
    static constexpr double default_rate = 120.0;
    // A long stall (window dragged, debugger) does not turn into a burst of steps.
    static constexpr double max_frame_time = 0.25;

    explicit FixedStep(double rate = default_rate);

    double dt() const;
    int advance(double frame_time);
    // How far the time is between the last step and the next one, from 0 to 1: the
    // picture is drawn that far between the two steps, so it moves evenly (CEL-00069).
    double alpha() const;

private:
    double dt_;
    double accumulated_ = 0.0;
};

} // namespace ce::core
