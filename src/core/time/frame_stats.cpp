#include "core/time/frame_stats.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace ce::core
{

void FrameStats::add(double seconds)
{
    frames_.push_back(seconds);
}

int FrameStats::count() const
{
    return static_cast<int>(frames_.size());
}

double FrameStats::mean() const
{
    if (frames_.empty())
    {
        return 0.0;
    }
    return std::accumulate(frames_.begin(), frames_.end(), 0.0) /
           static_cast<double>(frames_.size());
}

double FrameStats::percentile(double share) const
{
    if (frames_.empty())
    {
        return 0.0;
    }
    std::vector<double> sorted = frames_;
    std::sort(sorted.begin(), sorted.end());
    const double place =
        std::ceil(std::clamp(share, 0.0, 1.0) * static_cast<double>(sorted.size()));
    const auto index = static_cast<std::size_t>(std::max(place, 1.0)) - 1;
    return sorted[index];
}

double FrameStats::worst() const
{
    if (frames_.empty())
    {
        return 0.0;
    }
    return *std::max_element(frames_.begin(), frames_.end());
}

void FrameMeter::add(double seconds)
{
    time_ += seconds;
    ++frames_;
    slowest_ = std::max(slowest_, seconds);
    if (time_ >= 1.0)
    {
        fps_ = static_cast<int>(std::lround(frames_ / time_));
        worst_ = slowest_;
        time_ = 0.0;
        frames_ = 0;
        slowest_ = 0.0;
    }
}

int FrameMeter::fps() const
{
    return fps_;
}

double FrameMeter::worst() const
{
    return worst_;
}

} // namespace ce::core
