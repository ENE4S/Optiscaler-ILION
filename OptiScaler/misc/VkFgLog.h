#pragma once
#include "SysUtils.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <vector>

// ILION 1.5.6 Beta 8: what a NVNGX frame generator really delivers on Vulkan, for the log only. Everything is counted:
// real frames at the generator's first evaluation of each one, presents at vkQueuePresentKHR's return and the time
// between them on the CPU. What the monitor then shows isn't known here. Nothing in the menu reads it: it checks the
// figures of the panel (IlionDynamicMfg), which are counted apart.
namespace VkFgLog
{
inline std::atomic<uint64_t> realFrames { 0 };
inline std::atomic<double> lastReal { 0.0 };
inline std::atomic<uint32_t> asked { 0 }; // generated frames per real one the game asks for

// Called with frame index 1 of each set
inline void NoteReal(uint32_t generated)
{
    asked = generated;
    realFrames++;
    lastReal = Util::MillisecondsNow();
}

// Presents of one queue come one at a time, the game's swapchain only
inline void NotePresent(double nowMs)
{
    static std::vector<double> intervals;
    static double last = 0.0, start = 0.0;
    static uint64_t realAtStart = 0;

    if (last <= 0.0 || nowMs - last > 1000.0 || nowMs < last ||
        nowMs - lastReal.load() > 250.0) // FG off (a menu, the switch): never mixed with a window that generates
    {
        intervals.clear();
        start = last = nowMs;
        realAtStart = realFrames.load();
        return;
    }

    intervals.push_back(nowMs - last);
    last = nowMs;

    const double span = nowMs - start;
    if (span < 5000.0)
        return;

    const uint64_t real = realFrames.load() - realAtStart;

    if (real > 0)
    {
        // Evenness: how much each interval differs from the next one, 0 % when the frames go out evenly spaced
        double uneven = 0.0;
        for (size_t i = 1; i < intervals.size(); i++)
        {
            const double sum = intervals[i] + intervals[i - 1];
            uneven += sum > 0.0 ? std::abs(intervals[i] - intervals[i - 1]) / sum : 0.0;
        }
        uneven = intervals.size() > 1 ? uneven * 100.0 / (double) (intervals.size() - 1) : 0.0;

        const double presents = (double) intervals.size();
        std::sort(intervals.begin(), intervals.end());

        LOG_INFO("ILION FG Vulkan counted: asked {}X, real {:.1f}/s, presented {:.1f}/s, {:.2f} per real frame, "
                 "interval median {:.2f} ms, 99% {:.2f} ms, max {:.2f} ms, uneven {:.0f}%",
                 asked.load() + 1, real * 1000.0 / span, presents * 1000.0 / span, presents / (double) real,
                 intervals[intervals.size() / 2], intervals[intervals.size() * 99 / 100], intervals.back(), uneven);
    }

    intervals.clear();
    start = nowMs;
    realAtStart = realFrames.load();
}
} // namespace VkFgLog
