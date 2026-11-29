#pragma once

#include <vector>

namespace ce::core
{

// Frame times of a run, in seconds: how long a frame takes on average, in 95 of 100
// frames and at worst. A smooth game keeps all of them well under one screen refresh.
class FrameStats
{
public:
    void add(double seconds);

    int count() const;
    double mean() const;
    // The time that the given share of frames (0..1) do not exceed.
    double percentile(double share) const;
    double worst() const;

private:
    std::vector<double> frames_;
};

// Frames per second and the slowest frame, counted over each second of play.
class FrameMeter
{
public:
    void add(double seconds);

    int fps() const;
    double worst() const;

private:
    double time_ = 0.0;
    int frames_ = 0;
    double slowest_ = 0.0;
    int fps_ = 0;
    double worst_ = 0.0;
};

} // namespace ce::core
