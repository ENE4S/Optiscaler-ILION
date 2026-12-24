#pragma once

#include "SysUtils.h"

#include <string>

// ILION 1.5.5 Experimental (External MFG): an external DLSSG replacement that generates with AMD's FFX library has no
// swapchain, ILION and the game keep it. AMD's library has a flag for that (FFX_FRAMEGENERATION_FLAG_NO_SWAPCHAIN_
// CONTEXT_NOTIFY): without the flag it refuses the configuration of every frame, takes each one as a reset and
// gives back a copy of the current frame, so the FPS go up and the movement doesn't.
//
// For a replacement whose manifest asks for it ([Compat] FfxNoSwapchain = <AMD's dll>) the flag is added to that call,
// in memory and only when the call brings no swapchain. Neither dll is changed on disk and no other provider is touched.
namespace ExternalFfxFix
{
// Once the replacement's dll is loaded and before anything of it is called. False when it couldn't be put in place
bool Install(HMODULE provider, const std::string& name, const std::string& ffxDll);
} // namespace ExternalFfxFix
