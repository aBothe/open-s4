// game/trace/FrameStatisticsLine.cpp - FrameStatisticsLine::Update (0x581760); see FrameStatisticsLine.hpp
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_crt.h"
#include "UnwindGuard.hpp"
#include "game/ConcatStrings.hpp"
#include "game/trace/FrameStatisticsLine.hpp"
#include "game/trace/TraceText.hpp"

namespace game {
namespace trace {

namespace {

/* the format of the original's sprintf (0x665A98): seven doubles, then the int NetSent */
const char kStatisticsFormat[] = " - FPS: %3.2f Total: %3.0f%% Logic: %3.0f%% AI: %3.0f%% Script: %3.0f%% Tiling: %3.0f%% Animals: "
                                 "%3.0f%% NetSent: %d";

/* The erase(0, count) of the original with count = min(size, npos): the tail moves to the front (memmove), then the string is
 * grown to the new size without keeping the old buffer and terminated there. Nothing is done for count 0. */
void EraseLeadingCount(msvc6::MsvcString *text)
{
    const unsigned npos = msvc6::StringOps<char>::Npos();
    const unsigned size = text->len;
    const unsigned count = size < npos ? size : npos;
    if (count == 0)
        return;
    const unsigned newSize = size - count;
    crt_memmove(text->ptr, text->ptr + count, newSize);
    if (msvcp_string_grow(text, newSize, false))
        msvcp_string_eos(text, newSize);
}

/* A shared buffer (the count byte before it is 1..0xFE) is unshared before it is changed: the reference is dropped (_Tidy(true))
 * and the text is copied again from the old buffer. */
void UnshareBuffer(msvc6::MsvcString *text)
{
    if (text->ptr == nullptr)
        return;
    const uint8_t count = reinterpret_cast<uint8_t *>(text->ptr)[-1];
    if (count == 0 || count == 0xFF)
        return;
    const char *oldBuffer = text->ptr;
    msvc6::StringOps<char>::Tidy(text, true);
    text->Assign(oldBuffer, msvc6::StringOps<char>::Length(oldBuffer));
}

} // namespace

/* 0x7B8EB0 */
msvc6::MsvcString &FrameStatisticsLine::StatisticsText()
{
    alignas(4) static uint8_t storage[16]{}; return reinterpret_cast<msvc6::MsvcString &>(storage); /* 0x7B8EB0 */
}

/* 0x7B8EA0 */
msvc6::MsvcString &FrameStatisticsLine::CombinedText()
{
    alignas(4) static uint8_t storage[16]{}; return reinterpret_cast<msvc6::MsvcString &>(storage); /* 0x7B8EA0 */
}

/* 0x581760 (cdecl, eight arguments; ret 0). Original order: statistics = a copy of the sprintf result (the formatted text is
 * built, copied with substr and released); StatisticsText = statistics; statistics is unshared, its front erased and released;
 * combined = ConcatStrings(TraceText, StatisticsText); CombinedText = combined; combined is unshared, its front erased and
 * released. The original pushes all seven doubles and the int; sprintf reads them in the format's order. */
void FrameStatisticsLine::Update(float fps, float total, float logic, float ai, float script, float tiling, float animals,
                                 int32_t netSent)
{
    msvc6::MsvcString statistics;
    statistics.InitEmpty();
    msvc6::UnwindGuard onThrowStatistics([&statistics] { statistics.Free(); });

    char buffer[1024];
    crt_sprintf(buffer, kStatisticsFormat, (double)fps, (double)total, (double)logic, (double)ai, (double)script, (double)tiling,
                (double)animals, netSent);

    msvc6::MsvcString formatted;
    formatted.InitEmpty();
    msvc6::UnwindGuard onThrowFormatted([&formatted] { formatted.Free(); });
    formatted.Assign(buffer, msvc6::StringOps<char>::Length(buffer));

    msvc6::MsvcString copy;
    msvcp_string_substr_ctor(&copy, &formatted, 0, msvc6::StringOps<char>::Npos(), &formatted.allocator);
    msvc6::UnwindGuard onThrowCopy([&copy] { copy.Free(); });
    statistics.Assign(copy);
    onThrowCopy.Dismiss();
    copy.Free();

    onThrowFormatted.Dismiss();
    formatted.Free();

    StatisticsText().Assign(statistics);

    msvcp_string_split(&statistics);
    EraseLeadingCount(&statistics);
    onThrowStatistics.Dismiss();
    statistics.Free();

    msvc6::MsvcString combined;
    combined.allocator = 0;
    combined.ptr = nullptr;
    combined.len = 0;
    combined.res = 0;
    msvc6::UnwindGuard onThrowCombined([&combined] { combined.ReleaseShared(); });
    ConcatStringsCopy(&combined, &TraceText::Current().value, &StatisticsText());

    CombinedText().Assign(combined);

    UnshareBuffer(&combined);
    EraseLeadingCount(&combined);
    onThrowCombined.Dismiss();
    combined.Free();
}

/* hook thunk: 0x581760 */
void CC_CDECL S4R_FrameStatisticsLine_Update_581760(float fps, float total, float logic, float ai, float script, float tiling,
                                                    float animals, int32_t netSent)
{
    FrameStatisticsLine::Update(fps, total, logic, ai, script, tiling, animals, netSent);
    S4R_NO_TAIL_JUMP();
}

} // namespace trace
} // namespace game
