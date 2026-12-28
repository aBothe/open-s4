/* game/CMapGeneratorHost.hpp - the CMapGeneratorHost class (RTTI CMapGeneratorHost, vtable 0x5E8DF8). The fields that the
   rebuilt methods use are named; their meaning is partly guessed. The rest of the object (0xD8, 0xFC, 0xC4..0x11F) is
   not named yet. The class name comes from the RTTI name. */
#ifndef S4R_CMAPGENERATORHOST_HPP
#define S4R_CMAPGENERATORHOST_HPP

#include <stddef.h>
#include "msvc6.h"

namespace io {
class CMapFile;
}

class CMapGeneratorHost {
public:
    /* +0x00: the vtable pointer (0x5E8DF8 for CMapGeneratorHost itself) */
    uintptr_t vtable;

    /* 0x4F1640 (thiscall, one argument: the parameter block (0x2E dwords, copied to +0x0C); ret 4; returns this): the constructor
       of the object in the memory the caller allocated. Sets the vtable, calls 0x40EAC0 (CDecoObjects::EnsureObjectInfoLoaded) on the deco object table,
       clears isInitialized and cellCount, runs ResetSubBlock, copies the parameters, clears the cell arrays, clamps mapSideCells to 0x40 .. 0x400
       and clears its low six bits, and clamps field2C to 1 .. 9. The listing has no EH frame. */
    CMapGeneratorHost *Construct(const void *params);

    /* 0x4F16E0 (thiscall, one argument, ret 4; virtual slot 0): returns the constant 2. The argument is not read. The name is a
       guess from the slot. */
    int32_t Slot0(int32_t unused);

    /* 0x4F1860 (thiscall, one argument (not read), ret 4; virtual slot 1): resets the arrays and the work fields, sizes the
       two cell arrays at +0x138 and +0x13C to dim * dim dwords (zeroed), and sets the cell marks. Returns the count (dim * dim)
       when it is above 0, otherwise 0. */
    int32_t Init(uint32_t unused);

    /* 0x4F1930 (thiscall, no arguments; ret 0; virtual slot 2): when isInitialized is set, for each cell i below the count, calls
       0x4F1760 (the cell's value; its result is not read) and sets bit 0 of the byte at +0x13C + 4 * i + 2 when bit 4 of the
       table byte 0x681CF8 + (the byte at +0x138 + 4 * i + 1) is set. */
    void MarkCellsByKindTable();

    /* 0x4F16F0 (thiscall, no arguments; ret 0; virtual slot 3): returns the int32 at +0xD0 */
    int32_t ReturnField0D0();

    /* 0x4F1700 (thiscall, no arguments; ret 0; virtual slot 4): returns the int32 at +0x138 (the pointer to the first cell array) */
    int32_t ReturnField138();

    /* 0x4F1710 (thiscall, no arguments; ret 0; virtual slot 5): returns the int32 at +0x13C (the pointer to the second cell array) */
    int32_t ReturnField13C();

    /* 0x4F1720 (thiscall, no arguments; ret 0; virtual slot 8): returns false (the name is a guess from the value) */
    bool ReturnFalse();

    /* 0x4F1C30 (thiscall, three arguments: the index, the value A, the value B; ret 0xC; virtual slot 7): when the index is
       1 to 8, stores the value A at +0xD8 + index * 4 and the value B at +0xFC + index * 4 (two tables of 8 dwords, the names
       are not known); other indexes do nothing. */
    void SetTablePair(int32_t index, int32_t valueA, int32_t valueB);

    /* 0x4F1730 (thiscall, one argument: the flags; ret 4; virtual slot 9): the scalar deleting destructor. Runs the cleanup
       0x4F17D0 after setting the vtable, then deletes the object (operator delete at 0x5AFEF6) when bit 0 of flags is set.
       Returns this. */
    CMapGeneratorHost *ScalarDeletingDtor(uint32_t flags);

    /* 0x4F1990 (thiscall, three stack arguments: x, y, kind; ret 0xC; not a vtable slot; returns bool in al). Returns false
       without a change when x or y is not below widthCells (unsigned), when the cell at W * y + x (4 bytes per cell, W = widthCells)
       has a kind in byte 0 or a mark in bits 0x43 of byte 2, or when a cell of the neighbour lists is not free. Otherwise
       stores the kind in byte 0 of the cell, and marks the cells of the neighbour lists: the offsets 0 .. n14 - 1 get bit 0x41
       (only when the flag from the table 0x682A38 is 0; otherwise the cell itself gets bit 0x42), and the offsets n14 .. n24 - 1
       get bit 0x40. The offsets are the (dx, dy) byte pairs at 0x66E6EC + 4 * k; n14 and n24 are the word at 0x66E5BC + 4 * v
       for the table values v14 and v24 of the table 0x682A38 (its call 0x40EAE0). Returns true. */
    bool TryPlaceKind(uint32_t x, uint32_t y, uint32_t kind);

    /* 0x4F1820 (thiscall, no arguments; ret 0): zeroes the 0x5C bytes of the sub-block at +0xC4 and sets its three dwords:
       +0xC4 = 0x5C (the size), +0xC8 = 1, +0xCC = 9. The return value (eax) is 0 and nothing reads it. */
    void ResetSubBlock();

    /* 0x4F17D0 (thiscall, no arguments; ret 0): the cleanup. Does nothing when isInitialized is 0. Otherwise deletes the two cell arrays
       (operator delete at 0x5AFEF6, the second array first), clears their pointers, runs ResetSubBlock, clears cellCount and isInitialized. */
    void Cleanup();

    /* 0x4F1750 (thiscall, no arguments; ret 0): stores the CMapGeneratorHost vtable (0x5E8DF8), then tail-jumps to Cleanup. */
    void SetVtableAndCleanup();

    /* 0x4F1760 (thiscall, one argument: the cell index i; ret 4): sets the low nibble of byte +2 of the cell i of the first
       array (cells138) from the difference of its kind with the kinds of the cells mapSideCells above and mapSideCells below (the signed
       compares of the listing decide when a neighbour exists; otherwise the cell's own kind is used). The difference d gives
       8 when zero and d / 2 + 8 otherwise (arithmetic shift). The high nibble is kept. Nothing is returned (its eax is not read). */
    void SetVerticalNibble(int32_t i);

    /* 0x4F1C60 (thiscall, one argument: the io::CMapFile to write to; ret 4): writes the four blocks of the generator state through
       the file's writer 0x404950 (thiscall on the file, five stack arguments; not rebuilt): (kind 1, sub 0, the 0x18 bytes at +0x120), (kind 0xD, sub 0, cells138,
       cellCount * 4 bytes), (kind 6, sub 0, cells13C, cellCount * 4 bytes), (kind 0xDC, sub 0, the 0x5C bytes at +0xC4). Returns nothing;
       the caller (CRandomMaps::RunGenerator) does not read eax. */
    void WriteBlocks(io::CMapFile *file);

    /* the fields used by the methods above, named after their use */
    uint8_t  isInitialized; /* +0x04: set by Init, cleared by the cleanup at 0x4F17D0 */
    int32_t  cellCount;     /* +0x08: the cell count (mapSideCells * mapSideCells) */
    uint8_t  pad0C[0x14 - 0x0C];
    int32_t  mapSideCells;  /* +0x14: the side of the map in cells (a guess) */
    uint8_t  pad18[0x2C - 0x18];
    int32_t  field2C;     /* +0x2C: copied to +0xD4 and +0x124 by Init */
    uint8_t  pad30[0xC4 - 0x30];
    int32_t  subBlockSize; /* +0xC4: 0x5C, the size of the sub-block (set by ResetSubBlock; WriteBlocks saves it) */
    int32_t  subBlockC8;   /* +0xC8: 1, set by ResetSubBlock */
    int32_t  subBlockCC;   /* +0xCC: 9, set by ResetSubBlock */
    int32_t  widthCells;  /* +0xD0: copied from mapSideCells by Init; the width of the cell grid */
    int32_t  field0D4;    /* +0xD4: copied from field2C by Init */
    uint8_t  padD8[0x120 - 0xD8];   /* +0xD8 and +0xFC: the table pairs of SetTablePair; the rest is not named */
    int32_t  field120;    /* +0x120: zeroed by Init */
    int32_t  field124;    /* +0x124: copied from field2C by Init */
    int32_t  field128;    /* +0x128: zeroed by Init */
    int32_t  field12C;    /* +0x12C: copied from mapSideCells by Init */
    int32_t  field130;    /* +0x130: zeroed by Init */
    int32_t  field134;    /* +0x134: zeroed by Init */
    uint8_t *cells138;    /* +0x138: the first cell array, cellCount dwords (the byte at +0 and +1 are used) */
    uint8_t *cells13C;    /* +0x13C: the second cell array, cellCount dwords (the byte at +2 holds the mark) */
};

static_assert(offsetof(CMapGeneratorHost, vtable) == 0x00, "vtable");
static_assert(offsetof(CMapGeneratorHost, isInitialized) == 0x04, "isInitialized");
static_assert(offsetof(CMapGeneratorHost, cellCount) == 0x08, "cellCount");
static_assert(offsetof(CMapGeneratorHost, mapSideCells) == 0x14, "mapSideCells");
static_assert(offsetof(CMapGeneratorHost, field2C) == 0x2C, "field2C");
static_assert(offsetof(CMapGeneratorHost, subBlockSize) == 0xC4, "subBlockSize");
static_assert(offsetof(CMapGeneratorHost, subBlockC8) == 0xC8, "subBlockC8");
static_assert(offsetof(CMapGeneratorHost, subBlockCC) == 0xCC, "subBlockCC");
static_assert(offsetof(CMapGeneratorHost, widthCells) == 0xD0, "widthCells");
static_assert(offsetof(CMapGeneratorHost, field0D4) == 0xD4, "field0D4");
static_assert(offsetof(CMapGeneratorHost, field120) == 0x120, "field120");
static_assert(offsetof(CMapGeneratorHost, field124) == 0x124, "field124");
static_assert(offsetof(CMapGeneratorHost, field128) == 0x128, "field128");
static_assert(offsetof(CMapGeneratorHost, field12C) == 0x12C, "field12C");
static_assert(offsetof(CMapGeneratorHost, field130) == 0x130, "field130");
static_assert(offsetof(CMapGeneratorHost, field134) == 0x134, "field134");
static_assert(offsetof(CMapGeneratorHost, cells138) == 0x138, "cells138");
static_assert(offsetof(CMapGeneratorHost, cells13C) == 0x13C, "cells13C");

/* the hook entries (thiscall) */
int32_t CC_THISCALL S4R_CMapGeneratorHost_Slot0(CMapGeneratorHost *self, int32_t unused);
int32_t CC_THISCALL S4R_CMapGeneratorHost_Init(CMapGeneratorHost *self, uint32_t unused); /* 0x4F1860 */
void CC_THISCALL S4R_CMapGeneratorHost_MarkCellsByKindTable(CMapGeneratorHost *self); /* 0x4F1930 */
bool CC_THISCALL S4R_CMapGeneratorHost_ReturnFalse(CMapGeneratorHost *self);
int32_t CC_THISCALL S4R_CMapGeneratorHost_ReturnField138(CMapGeneratorHost *self);
int32_t CC_THISCALL S4R_CMapGeneratorHost_ReturnField13C(CMapGeneratorHost *self);
int32_t CC_THISCALL S4R_CMapGeneratorHost_ReturnField0D0(CMapGeneratorHost *self);
void CC_THISCALL S4R_CMapGeneratorHost_SetTablePair(CMapGeneratorHost *self, int32_t index, int32_t valueA, int32_t valueB);
CMapGeneratorHost *CC_THISCALL S4R_CMapGeneratorHost_ScalarDeletingDtor(CMapGeneratorHost *self, uint32_t flags); /* 0x4F1730 */
bool CC_THISCALL S4R_CMapGeneratorHost_TryPlaceKind(CMapGeneratorHost *self, uint32_t x, uint32_t y, uint32_t kind); /* 0x4F1990 */
CMapGeneratorHost *CC_THISCALL S4R_CMapGeneratorHost_Construct(CMapGeneratorHost *self, const void *params); /* 0x4F1640 (ret 4) */
void CC_THISCALL S4R_CMapGeneratorHost_ResetSubBlock(CMapGeneratorHost *self); /* 0x4F1820 */
void CC_THISCALL S4R_CMapGeneratorHost_Cleanup(CMapGeneratorHost *self); /* 0x4F17D0 */
void CC_THISCALL S4R_CMapGeneratorHost_SetVtableAndCleanup(CMapGeneratorHost *self); /* 0x4F1750 (ret 0) */
void CC_THISCALL S4R_CMapGeneratorHost_SetVerticalNibble(CMapGeneratorHost *self, int32_t i); /* 0x4F1760 (ret 4) */
void CC_THISCALL S4R_CMapGeneratorHost_WriteBlocks(CMapGeneratorHost *self, io::CMapFile *file); /* 0x4F1C60 (ret 4) */

#endif
