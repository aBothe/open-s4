/* ToolCellFunctions.hpp - the free functions of the tool layer that belong to no class: calls into the original's
 * helpers with the map width, a cell lookup and a scan of the cell info grid. Their names are guesses from the calls.
 * The calls into S4Editor.exe that are not ported (0x41D1F0, 0x417110 and the rest) go through Original.hpp. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace tools {

/* 0x411310 (stdcall, one stack argument that is ignored; ret 4; returns the eax of the call it makes). */
int32_t CC_STDCALL S4R_ToolCallWithMapWidth(int32_t ignored);

/* 0x411340 (cdecl, no arguments; ret; returns the eax of its last call). */
int32_t CC_CDECL S4R_ToolCallWithMapWidthThrice();

/* 0x4113A0 (stdcall, three stack arguments; ret 0xC; returns al): adds an entry to the list at 0x48DAF4 through
 * 0x413460 (the object is the thiscall argument) and reports whether that returned a positive value. */
bool CC_STDCALL S4R_ToolTryAddEntry(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);

/* 0x4113E0 (stdcall, three stack arguments; ret 0xC; returns the eax of 0x4245B0): writes the first two of the arguments
 * into the random map setup object (0x424C20 and 0x424C40), then calls 0x4245B0. */
int32_t CC_STDCALL S4R_ToolRunSetupSteps(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);

/* 0x411380 (slot 4 of the vtable 0x445C0C of the map generator's host object; no arguments; ret; returns eax = the
 * pointer at 0x48DB18, the ground grid). The generator calls it after the moved data was switched (MovedData.hpp). */
uint8_t *CC_CDECL S4R_HostGroundGridPointer();

/* 0x411390 (slot 5 of the same vtable; no arguments; ret; returns eax = the pointer at 0x48DB1C, the cell info grid). */
uint8_t *CC_CDECL S4R_HostCellInfoGridPointer();

/* 0x4114E0 (cdecl, no arguments; ret; returns the map width in eax): stores the square of the width at 0x4879E4. */
int32_t CC_CDECL S4R_ToolStoreMapCellCount();

/* 0x411A40 (fastcall, the cell index in ecx; ret; returns 0x485238 (the first of the three values, which the case sets) or null):
 * the cell word's high nibble is the kind (0 to 3 use the enable bytes; other kinds return the triple unchanged). */
int32_t *CC_FASTCALL S4R_ToolTripleForCellWord(uint32_t cellIndex);

/* 0x413410 (stdcall, one stack argument; ret 4; returns al): true when a cell's info byte 0 is nonzero and equals the
 * argument, for any cell. */
int32_t CC_STDCALL S4R_ToolAnyCellInfoEquals(int32_t value);

/* 0x411270 (cdecl, no arguments; ret; returns the value it stores in 0x46CEE0, which is 1.65 times 256 truncated). */
int32_t CC_CDECL S4R_ToolStoreScaledValueA();

/* 0x411430 (cdecl, no arguments; ret; returns the value it stores in 0x485244, the same product as ScaledValueA). */
int32_t CC_CDECL S4R_ToolStoreScaledValueB();

} // namespace tools
} // namespace editor
