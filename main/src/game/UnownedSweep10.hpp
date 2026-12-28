/* UnownedSweep10.hpp - original functions of S4_Main.exe that no class owns (sweep 10): constant getters, byte and
   dword getters, argument returns, and small buffer helpers. Their owners are unknown, so they are free functions in
   namespace game::unowned; the owner is still to be found from the callers. */
#ifndef S4R_GAME_UNOWNEDSWEEP10_HPP
#define S4R_GAME_UNOWNEDSWEEP10_HPP

#include "msvc6.h"

namespace game {
namespace unowned {

/* 0x571500 (cdecl-compatible, no argument; ret 0; returns eax = 0x272) */
uint32_t CC_CDECL S4R_ReturnsConstant_571500();
/* 0x571930 (no argument; ret 0; returns eax = 0x361) */
uint32_t CC_CDECL S4R_ReturnsConstant_571930();
/* 0x5719C0 (no argument; ret 0; returns eax = 0x366) */
uint32_t CC_CDECL S4R_ReturnsConstant_5719C0();

/* 0x578D00 (thiscall, no argument; ret 0; returns al = byte at this + 0x4AD) */
uint8_t CC_THISCALL S4R_ByteAt4AD_578D00(void *self);

/* 0x57CD00 and 0x57CD10 (no argument; ret 0; return al = 1) */
uint8_t CC_CDECL S4R_ReturnsTrue_57CD00();
uint8_t CC_CDECL S4R_ReturnsTrue_57CD10();

/* 0x57E100 (thiscall, no argument; ret 0; returns eax = dword at this + 0x10) */
uint32_t CC_THISCALL S4R_DwordAt10_57E100(void *self);

/* 0x589130 (thiscall, no argument; ret 0): eax = (dword at this + 0x2C) -> dword at + 0xC, and 0x20. The object at + 0x2C
   is not known yet, so its type stays a literal offset. */
uint32_t CC_THISCALL S4R_FlagThroughPointer_589130(void *self);

/* 0x5811F0 (two stack arguments; ret 8; returns eax = the first argument) */
uint32_t CC_STDCALL S4R_ReturnsFirstArgument_5811F0(uint32_t first, uint32_t second);
/* 0x581200 (two stack arguments; ret 8; returns eax = the second argument) */
uint32_t CC_STDCALL S4R_ReturnsSecondArgument_581200(uint32_t first, uint32_t second);

/* 0x59F400 (thiscall, no argument; ret 0): frees the block whose pointer is the first dword of this; returns the
   eax of the free call */
uint32_t CC_THISCALL S4R_FreeFirstDword_59F400(void *self);

/* 0x594270 and 0x5942A0 (thiscall, no argument; ret 0): frees the block at this + 4, then zeroes the dwords at
   this + 4, + 8 and + 0xC; eax is 0 at the ret */
uint32_t CC_THISCALL S4R_ReleaseAndZero_594270(void *self);
uint32_t CC_THISCALL S4R_ReleaseAndZero_5942A0(void *self);

/* 0x594660 (three stack arguments: destination, count, source pointer; ret 0xC): stores the dword at the source
   into count consecutive dwords from the destination, advancing the destination even when it is null (the
   original's `test eax, eax` skips only the store). Returns eax: the destination after the loop, 0 when count is 0. */
uint32_t CC_STDCALL S4R_FillDwords_594660(uint32_t *destination, uint32_t count, const uint32_t *source);

} /* namespace unowned */
} /* namespace game */

#endif
