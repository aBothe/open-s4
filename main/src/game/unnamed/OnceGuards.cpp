/* game/unnamed/OnceGuards.cpp - the once-guards of OnceGuards.hpp */
#include "game/ai/config/CAIConfigInt.hpp"
#include "msvc6_string.h"
#include "config/CConfigVar.hpp"
#include "game/trace/FrameStatisticsLine.hpp"
#include "game/trace/TraceText.hpp"
#include "msvc6.h"
#include "game/unnamed/OnceGuards.hpp"

namespace {

/* the once-guard byte of the three trace strings (0x7B8E78) */
uint8_t traceStringGuard = 0;

/* the guard: a byte, a set bit means the string is released; the bit is set before the string is released, as the original does */
inline void RunOnceGuard(uint8_t &guard, uint8_t bit, void *object)
{
    if (guard & bit)
        return;
    guard = static_cast<uint8_t>(guard | bit);
    S4R_MsvcString_ClearAndRelease(static_cast<msvc6::MsvcString *>(object));
}

} /* namespace */

/* 0x4E9BE0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9BE0(void)
{
    RunOnceGuard(traceStringGuard, 0x01, &::game::trace::TraceText::Current());
    S4R_NO_TAIL_JUMP();
}

/* 0x4E9D40 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9D40(void)
{
    RunOnceGuard(traceStringGuard, 0x02, &::game::trace::FrameStatisticsLine::StatisticsText());
    S4R_NO_TAIL_JUMP();
}

/* 0x4E9D90 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9D90(void)
{
    RunOnceGuard(traceStringGuard, 0x04, &::game::trace::FrameStatisticsLine::CombinedText());
    S4R_NO_TAIL_JUMP();
}

/* 0x501AE0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_501AE0(void)
{
    static uint8_t guard = 0; /* 0x7D2818 */
    if (!(guard & 0x01)) {
        guard = static_cast<uint8_t>(guard | 0x01);
        S4R_CConfigVar_SetVtableOnly(reinterpret_cast<config::CConfigVar *>(&::game::ai::config::CAIConfigInt::DTMaxSoldiersPerTaskForceVar()));
    }
    S4R_NO_TAIL_JUMP();
}
