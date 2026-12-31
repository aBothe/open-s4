/* RandomMapSetup.cpp - the functions of RandomMapSetup (S4Editor.exe 0x424950 - 0x424EC0 and 0x4245B0), ported from the
 * listings. Each one does what the listing does, including the byte offsets of the cell accessors. Not ported: 0x424490
 * (the random map run), 0x424D40 and 0x424E10 (they read files through 0x410E30), 0x424FA0 (allocates a grid),
 * 0x424F80 (x87 code), 0x4248A0 (the same instructions as S4_Main.exe; it still calls the ported Reset).
 */
#include "mapsupport/RandomMapSetup.hpp"

#include "mapsupport/MapSupportGlobals.hpp"

namespace editor {
namespace mapsupport {

namespace {

/* copies the text with its terminating zero, as the original does (no bound: a longer name overruns the next slot) */
void CopyTextWithTerminator(char *destination, const char *source) {
    for (;;) {
        char character = *source++;
        *destination++ = character;
        if (character == '\0') {
            return;
        }
    }
}

} // namespace

/* 0x4245B0 (cdecl, no arguments, plain ret) */
void RandomMapSetup::StampSlotsIntoMinimap() {
    uint16_t *words = MinimapWords();
    if (words == nullptr) {
        return;
    }
    int32_t width = MapWidth();
    __builtin_memset(words, 0, static_cast<size_t>(static_cast<uint32_t>(width * width) * 2u));

    RandomMapSetup &setup = Instance();
    int32_t slotCount = setup.SlotCount();
    if (slotCount <= 0) {
        return;
    }
    for (int32_t slotNumber = 1; slotNumber <= slotCount; ++slotNumber) {
        int32_t index = static_cast<int32_t>(setup.SlotSecondValue(slotNumber)) +
                        static_cast<int32_t>(setup.SlotThirdValue(slotNumber)) * width;
        words[index] = static_cast<uint16_t>(0x4004 + ((slotNumber - 1) << 8));
    }
}

RandomMapSetup &RandomMapSetup::Instance() { return OriginalGlobal<RandomMapSetup>(0x485580); }

/* 0x424950 (thiscall, ret 0) */
int32_t RandomMapSetup::SlotCount() const { return ActiveSlotCount; }

/* 0x424960 (thiscall, ret 0) */
int32_t RandomMapSetup::RowCount() const { return ActiveRowCount; }

/* 0x4248B0 (thiscall, ret 0): one slot with defaults, one row, every cell value 0 flag 1, all row names empty */
void RandomMapSetup::Reset() {
    ActiveRowCount = 1;
    ActiveSlotCount = 1;
    for (int32_t column = 0; column < 8; ++column) {
        Slot &slot = Slots[column];
        slot.FirstValue = 0;
        slot.SecondValue = 0x80;
        slot.ThirdValue = 0x80;
        __builtin_memset(slot.Name, 0, sizeof(slot.Name));
        for (int32_t row = 0; row < 10; ++row) {
            Cells[row][column].Value = 0;
            Cells[row][column].Flag = 1;
        }
    }
    __builtin_memset(this, 0, sizeof(RowNames));
}

/* 0x424970 (thiscall, ret 0x10; returns 1, or 0 when the table has 8 slots) */
int32_t RandomMapSetup::AddSlot(uint32_t firstValue, uint32_t secondValue, uint32_t thirdValue, const char *name) {
    if (ActiveSlotCount >= 8) {
        return 0;
    }
    Slot &slot = Slots[ActiveSlotCount];
    slot.FirstValue = firstValue;
    slot.SecondValue = secondValue;
    slot.ThirdValue = thirdValue;
    ++ActiveSlotCount;
    CopyTextWithTerminator(slot.Name, name);
    return 1;
}

/* 0x424A10 (thiscall, ret 0; returns 1, or 0 when the table has 10 rows) */
int32_t RandomMapSetup::AddRow() {
    if (ActiveRowCount >= 10) {
        return 0;
    }
    for (int32_t column = 0; column < 8; ++column) {
        Cells[ActiveRowCount][column].Flag = 1;
        Cells[ActiveRowCount][column].Value = 0;
    }
    ++ActiveRowCount;
    return 1;
}

/* 0x424A60 (thiscall, ret 4; returns 1, or 0 when only one slot is left). The last slot moves into the slot number. */
int32_t RandomMapSetup::RemoveSlot(int32_t slotNumber) {
    if (ActiveSlotCount < 2) {
        return 0;
    }
    --ActiveSlotCount;
    Slots[slotNumber - 1] = Slots[ActiveSlotCount];
    return 1;
}

/* 0x424AB0 (thiscall, ret 4; returns 1, or 0 when only one row is left). The last row's cells move into the row. */
int32_t RandomMapSetup::RemoveRow(int32_t rowIndex) {
    if (ActiveRowCount < 2) {
        return 0;
    }
    for (int32_t column = 0; column < 8; ++column) {
        Cells[rowIndex][column] = Cells[ActiveRowCount - 1][column];
    }
    --ActiveRowCount;
    return 1;
}

/* 0x424B10 (thiscall, ret 4) */
uint32_t RandomMapSetup::SlotFirstValue(int32_t slotNumber) const { return Slots[slotNumber - 1].FirstValue; }

/* 0x424B30 (thiscall, ret 4) */
uint32_t RandomMapSetup::SlotSecondValue(int32_t slotNumber) const { return Slots[slotNumber - 1].SecondValue; }

/* 0x424B50 (thiscall, ret 4) */
uint32_t RandomMapSetup::SlotThirdValue(int32_t slotNumber) const { return Slots[slotNumber - 1].ThirdValue; }

/* 0x424B70 (thiscall, ret 4) */
char *RandomMapSetup::SlotName(int32_t slotNumber) { return Slots[slotNumber - 1].Name; }

/* 0x424B90 (thiscall, ret 4): the name of the row, 33 bytes per row at the start of the object */
char *RandomMapSetup::RowName(int32_t rowIndex) { return RowNames[rowIndex]; }

/* 0x424BA0 (thiscall, ret 8) */
void RandomMapSetup::SetSlotName(int32_t slotNumber, const char *text) {
    CopyTextWithTerminator(Slots[slotNumber - 1].Name, text);
}

/* 0x424BE0 (thiscall, ret 8) */
void RandomMapSetup::SetRowName(int32_t rowIndex, const char *text) { CopyTextWithTerminator(RowNames[rowIndex], text); }

/* 0x424C20 (thiscall, ret 8) */
void RandomMapSetup::SetSlotSecondValue(int32_t slotNumber, uint32_t value) { Slots[slotNumber - 1].SecondValue = value; }

/* 0x424C40 (thiscall, ret 8) */
void RandomMapSetup::SetSlotThirdValue(int32_t slotNumber, uint32_t value) { Slots[slotNumber - 1].ThirdValue = value; }

/* 0x424C60 (thiscall, ret 8) */
void RandomMapSetup::SetSlotFirstValue(int32_t slotNumber, uint32_t value) { Slots[slotNumber - 1].FirstValue = value; }

/* 0x424C80 (thiscall, ret 0xC): the byte at +0x2B1 + 2 * (column + 8 * row) */
void RandomMapSetup::SetCellSecondByte(int32_t column, int32_t row, uint8_t value) {
    reinterpret_cast<uint8_t *>(Cells)[2 * (column + 8 * row) - 1] = value;
}

/* 0x424CA0 (thiscall, ret 0xC): the byte at +0x2B0 + 2 * (column + 8 * row) */
void RandomMapSetup::SetCellFirstByte(int32_t column, int32_t row, uint8_t value) {
    reinterpret_cast<uint8_t *>(Cells)[2 * (column + 8 * row) - 2] = value;
}

/* 0x424CC0 (thiscall, ret 8; the byte zero-extended) */
uint32_t RandomMapSetup::CellSecondByte(int32_t column, int32_t row) const {
    return reinterpret_cast<const uint8_t *>(Cells)[2 * (column + 8 * row) - 1];
}

/* 0x424CE0 (thiscall, ret 8; the byte zero-extended) */
uint32_t RandomMapSetup::CellFirstByte(int32_t column, int32_t row) const {
    return reinterpret_cast<const uint8_t *>(Cells)[2 * (column + 8 * row) - 2];
}

/* 0x424D00 (thiscall, ret 4; copies the slots and returns their size, 45 bytes each) */
int32_t RandomMapSetup::CopySlots(uint8_t *destination) const {
    int32_t byteCount = ActiveSlotCount * 45;
    __builtin_memcpy(destination, Slots, static_cast<size_t>(byteCount));
    return ActiveSlotCount * 45;
}

/* 0x424DB0 (thiscall, ret 8; the 33 name bytes, then the row's cells of 2 bytes per slot; returns 33 + 2 * slots) */
int32_t RandomMapSetup::CopyRow(uint8_t *destination, int32_t rowIndex) const {
    __builtin_memcpy(destination, RowNames[rowIndex], 33);
    __builtin_memcpy(destination + 33, Cells[rowIndex], static_cast<size_t>(ActiveSlotCount * 2));
    return ActiveSlotCount * 2 + 33;
}

/* 0x424EC0 (thiscall, ret 0; returns 1 when every row's values name slots in order, else 0). Value 0xFF is no value.
 * The first slot of a row must be used; once a row's slot is unused, no later one may be used. */
int32_t RandomMapSetup::CellsAreValid() const {
    for (int32_t row = 0; row < ActiveRowCount; ++row) {
        uint32_t slotUsed[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        for (int32_t column = 0; column < ActiveSlotCount; ++column) {
            int32_t value = Cells[row][column].Value;
            if (value == 0xFF) {
                continue;
            }
            if (value >= ActiveSlotCount) {
                return 0;
            }
            slotUsed[value] = 1;
        }
        if (slotUsed[0] == 0) {
            return 0;
        }
        bool inUsedPrefix = true;
        for (int32_t slot = 0; slot < 8; ++slot) {
            if (inUsedPrefix) {
                if (slotUsed[slot] == 0) {
                    inUsedPrefix = false;
                }
            } else if (slotUsed[slot] != 0) {
                return 0;
            }
        }
    }
    return 1;
}

/* hook entry points */

void CC_CDECL S4R_RandomMapSetup_StampSlotsIntoMinimap() { RandomMapSetup::StampSlotsIntoMinimap(); }

int32_t CC_THISCALL S4R_RandomMapSetup_SlotCount(RandomMapSetup *self) { return self->SlotCount(); }

int32_t CC_THISCALL S4R_RandomMapSetup_RowCount(RandomMapSetup *self) { return self->RowCount(); }

void CC_THISCALL S4R_RandomMapSetup_Reset(RandomMapSetup *self) { self->Reset(); }

int32_t CC_THISCALL S4R_RandomMapSetup_AddSlot(RandomMapSetup *self, uint32_t firstValue, uint32_t secondValue, uint32_t thirdValue, const char *name)
{
    return self->AddSlot(firstValue, secondValue, thirdValue, name);
}

int32_t CC_THISCALL S4R_RandomMapSetup_AddRow(RandomMapSetup *self) { return self->AddRow(); }

int32_t CC_THISCALL S4R_RandomMapSetup_RemoveSlot(RandomMapSetup *self, int32_t slotNumber) { return self->RemoveSlot(slotNumber); }

int32_t CC_THISCALL S4R_RandomMapSetup_RemoveRow(RandomMapSetup *self, int32_t rowIndex) { return self->RemoveRow(rowIndex); }

uint32_t CC_THISCALL S4R_RandomMapSetup_SlotFirstValue(RandomMapSetup *self, int32_t slotNumber) { return self->SlotFirstValue(slotNumber); }

uint32_t CC_THISCALL S4R_RandomMapSetup_SlotSecondValue(RandomMapSetup *self, int32_t slotNumber) { return self->SlotSecondValue(slotNumber); }

uint32_t CC_THISCALL S4R_RandomMapSetup_SlotThirdValue(RandomMapSetup *self, int32_t slotNumber) { return self->SlotThirdValue(slotNumber); }

char *CC_THISCALL S4R_RandomMapSetup_SlotName(RandomMapSetup *self, int32_t slotNumber) { return self->SlotName(slotNumber); }

char *CC_THISCALL S4R_RandomMapSetup_RowName(RandomMapSetup *self, int32_t rowIndex) { return self->RowName(rowIndex); }

void CC_THISCALL S4R_RandomMapSetup_SetSlotName(RandomMapSetup *self, int32_t slotNumber, const char *text) { self->SetSlotName(slotNumber, text); }

void CC_THISCALL S4R_RandomMapSetup_SetRowName(RandomMapSetup *self, int32_t rowIndex, const char *text) { self->SetRowName(rowIndex, text); }

void CC_THISCALL S4R_RandomMapSetup_SetSlotSecondValue(RandomMapSetup *self, int32_t slotNumber, uint32_t value) { self->SetSlotSecondValue(slotNumber, value); }

void CC_THISCALL S4R_RandomMapSetup_SetSlotThirdValue(RandomMapSetup *self, int32_t slotNumber, uint32_t value) { self->SetSlotThirdValue(slotNumber, value); }

void CC_THISCALL S4R_RandomMapSetup_SetSlotFirstValue(RandomMapSetup *self, int32_t slotNumber, uint32_t value) { self->SetSlotFirstValue(slotNumber, value); }

void CC_THISCALL S4R_RandomMapSetup_SetCellSecondByte(RandomMapSetup *self, int32_t column, int32_t row, uint8_t value) { self->SetCellSecondByte(column, row, value); }

void CC_THISCALL S4R_RandomMapSetup_SetCellFirstByte(RandomMapSetup *self, int32_t column, int32_t row, uint8_t value) { self->SetCellFirstByte(column, row, value); }

uint32_t CC_THISCALL S4R_RandomMapSetup_CellSecondByte(RandomMapSetup *self, int32_t column, int32_t row) { return self->CellSecondByte(column, row); }

uint32_t CC_THISCALL S4R_RandomMapSetup_CellFirstByte(RandomMapSetup *self, int32_t column, int32_t row) { return self->CellFirstByte(column, row); }

int32_t CC_THISCALL S4R_RandomMapSetup_CopySlots(RandomMapSetup *self, uint8_t *destination) { return self->CopySlots(destination); }

int32_t CC_THISCALL S4R_RandomMapSetup_CopyRow(RandomMapSetup *self, uint8_t *destination, int32_t rowIndex) { return self->CopyRow(destination, rowIndex); }

int32_t CC_THISCALL S4R_RandomMapSetup_CellsAreValid(RandomMapSetup *self) { return self->CellsAreValid(); }

} // namespace mapsupport
} // namespace editor
