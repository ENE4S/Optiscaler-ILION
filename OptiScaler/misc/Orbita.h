#pragma once

// ORBITA, ILION's own frame generator. An NGX DLSSG library in OptiScaler\custom\ORBITA, used in two ways:
//   FG output Orbita       its own clock paces the frames, x2, x3 and the dynamic mode
//   FG input NvngxFG       in place of the game's DLSSG, paced by Streamline as the others: the comparison of generators
namespace Orbita
{
inline constexpr const char* kEngine = "ORBITA";            // Its folder in OptiScaler\custom, and its name in the ini
inline constexpr const char* kTitle = "\xC3\x93" "RBITA"; // As it is shown (UTF-8), always in radioactive amber
inline constexpr int kMaxFrames = 2;                        // x3, what it was approved for
} // namespace Orbita
