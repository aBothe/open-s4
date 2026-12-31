/* RandomMapSetup.hpp - the table that the random map dialog of S4Editor.exe keeps at 0x485580: up to 8 slots (players)
 * of 45 bytes (three dwords and a 33-byte name), up to 10 names of 33 bytes (rows), and up to 10 rows of 8 cells of two
 * bytes (value and flag). Layout as the listings read it; the object is shared with the original code, so it is kept
 * byte for byte. The names are guesses from the listings (the original has no symbols).
 *
 * Slot numbers are 1-based as the original's functions take them: slot n is Slots[n - 1]. The cell byte accessors read
 * the byte before a cell (see CellFirstByte). Thunks S4R_* keep the original's convention (ecx = this, ret N).
 */
#ifndef S4E_MAPSUPPORT_RANDOMMAPSETUP_HPP
#define S4E_MAPSUPPORT_RANDOMMAPSETUP_HPP

#include <stddef.h>
#include <stdint.h>

#include "Original.hpp"
#include "msvc6.h"

namespace editor {
namespace mapsupport {

#pragma pack(push, 1)

class RandomMapSetup {
public:
    /* 45 bytes; a slot of the table at +0x14A */
    struct Slot {
        uint32_t FirstValue;  /* +0 (0 after Reset; guess: a kind) */
        uint32_t SecondValue; /* +4 (0x80 after Reset; guess) */
        uint32_t ThirdValue;  /* +8 (0x80 after Reset; guess) */
        char Name[33];        /* +0xC */
    };

    /* one cell of a row, two bytes; Value 0xFF is skipped by CellsAreValid (guess: no value) */
    struct Cell {
        uint8_t Value; /* +0 */
        uint8_t Flag;  /* +1 (1 for a new cell) */
    };

    static RandomMapSetup &Instance(); /* the object at 0x485580 */

    /* 0x4245B0 (cdecl, no arguments, plain ret): clears the minimap words and stamps every slot into them */
    static void StampSlotsIntoMinimap();

    int32_t SlotCount() const;                                                 /* 0x424950 (thiscall, ret 0) */
    int32_t RowCount() const;                                                  /* 0x424960 (thiscall, ret 0) */
    void Reset();                                                              /* 0x4248B0 (thiscall, ret 0) */
    int32_t AddSlot(uint32_t firstValue, uint32_t secondValue, uint32_t thirdValue, const char *name); /* 0x424970, ret 0x10 */
    int32_t AddRow();                                                          /* 0x424A10 (thiscall, ret 0; returns 1 or 0) */
    int32_t RemoveSlot(int32_t slotNumber);                                    /* 0x424A60 (thiscall, ret 4) */
    int32_t RemoveRow(int32_t rowIndex);                                       /* 0x424AB0 (thiscall, ret 4) */

    uint32_t SlotFirstValue(int32_t slotNumber) const;  /* 0x424B10 (thiscall, ret 4) */
    uint32_t SlotSecondValue(int32_t slotNumber) const; /* 0x424B30 (thiscall, ret 4) */
    uint32_t SlotThirdValue(int32_t slotNumber) const;  /* 0x424B50 (thiscall, ret 4) */
    char *SlotName(int32_t slotNumber);                 /* 0x424B70 (thiscall, ret 4) */
    char *RowName(int32_t rowIndex);                    /* 0x424B90 (thiscall, ret 4) */
    void SetSlotName(int32_t slotNumber, const char *text);  /* 0x424BA0 (thiscall, ret 8) */
    void SetRowName(int32_t rowIndex, const char *text);     /* 0x424BE0 (thiscall, ret 8) */
    void SetSlotSecondValue(int32_t slotNumber, uint32_t value); /* 0x424C20 (thiscall, ret 8) */
    void SetSlotThirdValue(int32_t slotNumber, uint32_t value);  /* 0x424C40 (thiscall, ret 8) */
    void SetSlotFirstValue(int32_t slotNumber, uint32_t value);  /* 0x424C60 (thiscall, ret 8) */

    /* the byte one before the cell (column, row) in the cell table: index 2 * (column + 8 * row) - 1 for the second
     * byte, - 2 for the first. The original reads and writes these bytes that way; kept. */
    void SetCellSecondByte(int32_t column, int32_t row, uint8_t value); /* 0x424C80 (thiscall, ret 0xC) */
    void SetCellFirstByte(int32_t column, int32_t row, uint8_t value);  /* 0x424CA0 (thiscall, ret 0xC) */
    uint32_t CellSecondByte(int32_t column, int32_t row) const;         /* 0x424CC0 (thiscall, ret 8) */
    uint32_t CellFirstByte(int32_t column, int32_t row) const;          /* 0x424CE0 (thiscall, ret 8) */

    int32_t CopySlots(uint8_t *destination) const;                /* 0x424D00 (thiscall, ret 4; returns the bytes) */
    int32_t CopyRow(uint8_t *destination, int32_t rowIndex) const; /* 0x424DB0 (thiscall, ret 8; returns the bytes) */
    int32_t CellsAreValid() const;                                /* 0x424EC0 (thiscall, ret 0; returns 1 or 0) */

    /* the object's fields, in the order of the layout (see the file header) */
    char RowNames[10][33];          /* +0x000 */
    Slot Slots[8];                  /* +0x14A */
    Cell Cells[10][8];              /* +0x2B2 */
    uint8_t Unknown352[2];          /* +0x352 */
    int32_t ActiveSlotCount;        /* +0x354 */
    int32_t ActiveRowCount;         /* +0x358 */
};

#pragma pack(pop)

static_assert(offsetof(RandomMapSetup, RowNames) == 0x000, "RandomMapSetup::RowNames");
static_assert(offsetof(RandomMapSetup, Slots) == 0x14A, "RandomMapSetup::Slots");
static_assert(offsetof(RandomMapSetup, Cells) == 0x2B2, "RandomMapSetup::Cells");
static_assert(offsetof(RandomMapSetup, ActiveSlotCount) == 0x354, "RandomMapSetup::ActiveSlotCount");
static_assert(offsetof(RandomMapSetup, ActiveRowCount) == 0x358, "RandomMapSetup::ActiveRowCount");
static_assert(sizeof(RandomMapSetup::Slot) == 45, "RandomMapSetup::Slot size");
static_assert(sizeof(RandomMapSetup::Cell) == 2, "RandomMapSetup::Cell size");

/* hook entry points (the replacements of hooks\mapsupport.txt), one per ported function: the same convention as the
 * original, the object in ecx as the first argument */
void CC_CDECL S4R_RandomMapSetup_StampSlotsIntoMinimap();
int32_t CC_THISCALL S4R_RandomMapSetup_SlotCount(RandomMapSetup *self);
int32_t CC_THISCALL S4R_RandomMapSetup_RowCount(RandomMapSetup *self);
void CC_THISCALL S4R_RandomMapSetup_Reset(RandomMapSetup *self);
int32_t CC_THISCALL S4R_RandomMapSetup_AddSlot(RandomMapSetup *self, uint32_t firstValue, uint32_t secondValue, uint32_t thirdValue, const char *name);
int32_t CC_THISCALL S4R_RandomMapSetup_AddRow(RandomMapSetup *self);
int32_t CC_THISCALL S4R_RandomMapSetup_RemoveSlot(RandomMapSetup *self, int32_t slotNumber);
int32_t CC_THISCALL S4R_RandomMapSetup_RemoveRow(RandomMapSetup *self, int32_t rowIndex);
uint32_t CC_THISCALL S4R_RandomMapSetup_SlotFirstValue(RandomMapSetup *self, int32_t slotNumber);
uint32_t CC_THISCALL S4R_RandomMapSetup_SlotSecondValue(RandomMapSetup *self, int32_t slotNumber);
uint32_t CC_THISCALL S4R_RandomMapSetup_SlotThirdValue(RandomMapSetup *self, int32_t slotNumber);
char *CC_THISCALL S4R_RandomMapSetup_SlotName(RandomMapSetup *self, int32_t slotNumber);
char *CC_THISCALL S4R_RandomMapSetup_RowName(RandomMapSetup *self, int32_t rowIndex);
void CC_THISCALL S4R_RandomMapSetup_SetSlotName(RandomMapSetup *self, int32_t slotNumber, const char *text);
void CC_THISCALL S4R_RandomMapSetup_SetRowName(RandomMapSetup *self, int32_t rowIndex, const char *text);
void CC_THISCALL S4R_RandomMapSetup_SetSlotSecondValue(RandomMapSetup *self, int32_t slotNumber, uint32_t value);
void CC_THISCALL S4R_RandomMapSetup_SetSlotThirdValue(RandomMapSetup *self, int32_t slotNumber, uint32_t value);
void CC_THISCALL S4R_RandomMapSetup_SetSlotFirstValue(RandomMapSetup *self, int32_t slotNumber, uint32_t value);
void CC_THISCALL S4R_RandomMapSetup_SetCellSecondByte(RandomMapSetup *self, int32_t column, int32_t row, uint8_t value);
void CC_THISCALL S4R_RandomMapSetup_SetCellFirstByte(RandomMapSetup *self, int32_t column, int32_t row, uint8_t value);
uint32_t CC_THISCALL S4R_RandomMapSetup_CellSecondByte(RandomMapSetup *self, int32_t column, int32_t row);
uint32_t CC_THISCALL S4R_RandomMapSetup_CellFirstByte(RandomMapSetup *self, int32_t column, int32_t row);
int32_t CC_THISCALL S4R_RandomMapSetup_CopySlots(RandomMapSetup *self, uint8_t *destination);
int32_t CC_THISCALL S4R_RandomMapSetup_CopyRow(RandomMapSetup *self, uint8_t *destination, int32_t rowIndex);
int32_t CC_THISCALL S4R_RandomMapSetup_CellsAreValid(RandomMapSetup *self);

} // namespace mapsupport
} // namespace editor

#endif
