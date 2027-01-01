#include "pch.h"
#include "FrameLimit.h"

#include "Config.h"
#include <State.h>
#include <framegen/IFGFeature.h>
#include <framegen/flipmeter/FlipMeterFG_Dx12.h>
// #include "hooks/D3D11Hooks.h"

// https://learn.microsoft.com/en-us/windows/win32/sync/using-waitable-timer-objects
inline int FrameLimit::timer_sleep(int64_t hundred_ns)
{
    static HANDLE timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    LARGE_INTEGER due_time;

    due_time.QuadPart = -hundred_ns;

    if (!timer)
        return 1;

    if (!SetWaitableTimerEx(timer, &due_time, 0, NULL, NULL, NULL, 0))
        return 2;

    if (WaitForSingleObject(timer, 1000) != WAIT_OBJECT_0)
        return 3;

    return 0;
};

inline int FrameLimit::busywait_sleep(int64_t ns)
{
    auto current_time = Util::GetTimestamp();
    auto wait_until = current_time + ns;
    while (current_time < wait_until)
    {
        current_time = Util::GetTimestamp();
    }
    return 0;
}

inline int FrameLimit::combined_sleep(int64_t ns)
{
    constexpr int64_t busywait_threshold = 2'000'000; // 2ms
    int status {};
    auto current_time = Util::GetTimestamp();
    if (ns <= busywait_threshold)
        status = busywait_sleep(ns);
    else
        status = timer_sleep((ns - busywait_threshold) / 100);

    // Busy wait also covers a failed timer
    if (int64_t sleep_deviation = ns - (Util::GetTimestamp() - current_time); sleep_deviation > 0)
        busywait_sleep(sleep_deviation);

    return status;
}

float FrameLimit::targetFps()
{
    const auto fpsLimit = Config::Instance()->FramerateLimit.value_or_default();
    // ORBITA: in dynamic mode the output has its own rate and the game's frames run free under it. Otherwise the
    // presented frames stay under the display's refresh rate, or under a lower limit of the user's
    if (FlipMeterFG_Dx12::OwnGenerator())
    {
        const auto fg = State::Instance().CurrentFG();

        if (fg != nullptr && fg->IsGenerating())
        {
            if (FlipMeterFG_Dx12::DynamicFps() > 0.0f)
                return 0.0f;

            if (Config::Instance()->OrbitaAutoLimit.value_or_default())
                if (const float cap = FlipMeterFG_Dx12::DisplayCapFps(); cap > 0.0f && (fpsLimit <= 0.0f || cap < fpsLimit))
                    return cap;
        }
    }

    return fpsLimit;
}

float FrameLimit::outsideLimitFps() { return Config::Instance()->FramerateLimit.value_or_default(); }

bool FrameLimit::targetCapActive() { return targetFps() != outsideLimitFps(); }

// R4: each frame is due one interval after the previous deadline, not after the previous sleep ended, so the overshoot
// of each sleep no longer adds up (the real rate stayed a little under the limit). A frame more than one interval late
// (a hitch, a load, a lower limit) starts over from now, so no burst catches up. One deadline per place that limits.
void FrameLimit::waitUntilDue(uint64_t& previous_deadline, uint64_t min_interval_us)
{
    const uint64_t interval_ns = min_interval_us * 1000;
    const uint64_t current_time = Util::GetTimestamp();
    uint64_t deadline = previous_deadline + interval_ns;

    if (previous_deadline == 0 || current_time > deadline + interval_ns)
    {
        deadline = current_time;
    }
    else if (current_time < deadline)
    {
        if (auto res = combined_sleep(deadline - current_time); res)
            LOG_ERROR("Sleep command failed: {}", res);
    }

    previous_deadline = deadline;
}

void FrameLimit::sleep(bool fgActive)
{
    // ORBITA's cap belongs to ILION's own FG (fgActive, FG_Hooks); without it this is the plain FPS limit
    if (auto fpsCap = fgActive ? targetFps() : outsideLimitFps(); fpsCap != 0.0f)
    {
        uint64_t min_interval_us = std::clamp((uint64_t) (1'000'000 / fpsCap), 0ULL, 100'000'000ULL);

        // The limit counts presented frames, the real frames come once per batch: one real frame per generated
        // frames + 1. ILION used a fixed 2, so 3X/4X presented above the limit. The real count
        // now holds on D3D12 swapchains; the Vulkan -> D3D12 XeFG bridge keeps the fixed 2 until it is validated.
        // Outputs that report 0 (reprojection) keep 2.
        // At the Flip Meter's constant frame rate (upstream) the presented frames are fixed and their count per real
        // frame changes: the limit is then the real frames'
        const bool constantRate =
            State::Instance().activeFgOutput == FGOutput::FlipMeter && FlipMeterFG_Dx12::TargetFps() > 0.0f;

        if (fgActive && !constantRate)
        {
            auto& state = State::Instance();
            auto fg = state.currentFG;
            uint64_t factor = 2;

            if (fg != nullptr && state.swapchainInteropApi != SwapchainInteropApi::VkwDx12)
            {
                const auto generated = fg->GetInterpolatedFrameCount();
                // ORBITA reports 0 only while it generates nothing (the game's menus or its own FG off): halving
                // the limit then left the game at half the display's rate
                const bool none = state.activeFgOutput == FGOutput::Orbita;
                factor = generated >= 1 ? generated + 1 : none ? 1 : 2;
            }

            min_interval_us *= factor;
        }

        static uint64_t previous_deadline = 0;
        waitUntilDue(previous_deadline, min_interval_us);
    }
}
