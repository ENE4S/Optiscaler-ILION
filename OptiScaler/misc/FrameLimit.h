#pragma once
#include "SysUtils.h"

class FrameLimit
{
    static int timer_sleep(int64_t hundred_ns);
    static int busywait_sleep(int64_t ns);
    static int combined_sleep(int64_t ns);
    // The deadline pacing every limiting place shares (R4); each place keeps its own deadline
    static void waitUntilDue(uint64_t& previous_deadline, uint64_t min_interval_us);

  public:
    // What OptiScaler's own limiter holds for ILION's FG, in final (presented) frames: the FPS limit, or ORBITA's cap under
    // the display's rate when it is lower
    static float targetFps();
    // What Reflex / XeLL get: the FPS limit only. They pace the game's real frames and don't know every generator's
    // multiplier, so ORBITA's cap is held by OptiScaler's limiter instead (targetCapActive)
    static float outsideLimitFps();
    // ORBITA's cap is active: OptiScaler's limiter applies it, also where Reflex or XeLL would limit
    static bool targetCapActive();
    // ILION's FG present (fgActive) or the wrapped swapchain's present (plain FPS limit)
    static void sleep(bool fgActive);
};
