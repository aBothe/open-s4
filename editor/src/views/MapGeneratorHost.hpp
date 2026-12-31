/* MapGeneratorHost.hpp - the IMapGeneratorHost that MapGenerator.dll calls while it builds a random map. The original is an
 * object whose first dword is the exe's vtable 0x445C0C; this class replaces that vtable with its own. The DLL calls the nine
 * slots in this order, so the declarations keep it: no virtual destructor (it would take slot 0), no data members.
 *
 * Every slot is a thiscall method. The original slots are stdcall, cdecl or plain `ret`: the stack effect is the same as a
 * thiscall with the same arguments (the callee pops `ret N`), and the object is passed in ecx, which the original does not
 * read. The comments give each original's convention, its `ret N` and its address. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace views {

class MapGeneratorHost final {
public:
    /* slot 0, 0x411330 (one stack argument, ignored; ret 4; returns 2 in eax). */
    virtual int32_t ReturnsTwo(int32_t ignored);

    /* slot 1, 0x411310 (one stack argument, ignored; ret 4; returns 0, see the doubts of ToolCellFunctions.cpp). */
    virtual int32_t CallWithMapWidth(int32_t ignored);

    /* slot 2, 0x411340 (no arguments; ret; returns 0, see the doubts of ToolCellFunctions.cpp). */
    virtual int32_t CallWithMapWidthThrice();

    /* slot 3, 0x41DF40 (no arguments; ret; returns the map width in eax). */
    virtual int32_t MapWidth();

    /* slot 4, 0x411380 (no arguments; ret; returns the ground grid pointer in eax). */
    virtual uint8_t *GroundGridPointer();

    /* slot 5, 0x411390 (no arguments; ret; returns the cell info grid pointer in eax). */
    virtual uint8_t *CellInfoGridPointer();

    /* slot 6, 0x4113A0 (three stack arguments; ret 0xC; returns al): adds an entry to the map object list. */
    virtual bool TryAddEntry(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);

    /* slot 7, 0x4113E0 (three stack arguments; ret 0xC; returns the eax of 0x4245B0, the slot count). */
    virtual int32_t RunSetupSteps(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);

    /* slot 8, 0x411410 (no arguments; ret; returns al = 1). */
    virtual bool ReturnsTrue();
};

static_assert(sizeof(MapGeneratorHost) == 4, "the object is the vtable pointer that MapGenerator.dll reads");

} // namespace views
} // namespace editor
