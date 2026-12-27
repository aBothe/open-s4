// game/trace/FrameStatisticsLine.hpp - the frame statistics line (0x581760). Its globals are the std::strings at 0x7B8EB0
// (the statistics text, the copy of the formatted line) and 0x7B8EA0 (the trace text 0x7B8E90 followed by the statistics text);
// the names are guesses from what the function does with them. The text format is " - FPS: %3.2f Total: %3.0f%% Logic:
// %3.0f%% AI: %3.0f%% Script: " (the last value has no conversion in the format).
#ifndef S4R_GAME_TRACE_FRAMESTATISTICSLINE_HPP
#define S4R_GAME_TRACE_FRAMESTATISTICSLINE_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game {
namespace trace {

struct FrameStatisticsLine {
    /* 0x7B8EB0: the statistics text */
    static msvc6::MsvcString &StatisticsText();

    /* 0x7B8EA0: the trace text followed by the statistics text */
    static msvc6::MsvcString &CombinedText();

    /* 0x581760 (cdecl, eight arguments: the four percentages used by the format, then three unused stack arguments and an
     * unused int; ret 0; no result). The four floats are passed as doubles to sprintf, exactly. */
    static void Update(float fps, float total, float logic, float ai, float unusedArgument4, float unusedArgument5,
                       float unusedArgument6, int32_t unusedArgument7);
};

/* hook thunk: 0x581760 */
void CC_CDECL S4R_FrameStatisticsLine_Update_581760(float fps, float total, float logic, float ai, float unusedArgument4,
                                                    float unusedArgument5, float unusedArgument6, int32_t unusedArgument7);

} // namespace trace
} // namespace game

#endif
