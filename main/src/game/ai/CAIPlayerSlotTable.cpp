/*
 * CAIPlayerSlotTable.cpp - the AI's player slots; see CAIPlayerSlotTable.hpp.
 */
#include "s4.h"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "io/stream/CMemStream.hpp"

using io::stream::CMemStream;

namespace {
constexpr uintptr_t kDefaultRows = 0x00806DA0; /* 4 rows of 23 dwords: what a reset slot holds */
constexpr uint32_t  kDefaultKind = 2;
constexpr uint32_t  kSaveTag = 0xA5967720;

const uint32_t *DefaultRow(int row)
{
    return reinterpret_cast<const uint32_t *>(kDefaultRows) + row * game::ai::CAIPlayerSlotTable::kRowLength;
}
}

namespace game::ai {

/* 0x50F430 */
void CAIPlayerSlotTable::Slot::Reset()
{
    kind = kDefaultKind;
    current = rows[kDefaultKind];
    value4 = 0;
    for (int row = 0; row < kRowCount; row++) {
        const uint32_t *defaults = DefaultRow(row);
        for (int i = 0; i < kRowLength; i++)
            rows[row][i] = defaults[i];
    }
}

/* 0x50F470: the save holds the last index of a row, so a shorter row is filled up with the defaults */
void CAIPlayerSlotTable::Slot::Load(CMemStream &stream)
{
    uint32_t loadedKind = stream.ReadIndex(0, kRowCount - 1);
    uint32_t loadedValue = stream.ReadDword();
    kind = loadedKind;
    value4 = loadedValue;
    current = rows[loadedKind];
    int last = static_cast<int>(stream.ReadIndex(0, kRowLength - 1));
    for (int row = 0; row < kRowCount; row++) {
        int i = 0;
        for (; i <= last; i++)
            stream >> rows[row][i];
        const uint32_t *defaults = DefaultRow(row);
        for (; i < kRowLength; i++)
            rows[row][i] = defaults[i];
    }
}

/* 0x50F540 */
void CAIPlayerSlotTable::Slot::Save(CMemStream &stream)
{
    stream << kind << value4 << kRowLength - 1;
    for (int row = 0; row < kRowCount; row++) {
        for (int i = 0; i < kRowLength; i++)
            stream << rows[row][i];
    }
}

/* 0x50F590 */
void CAIPlayerSlotTable::Reset()
{
    for (Slot &slot : slots)
        slot.Reset();
}

/* 0x50F5B0: the slots that the save does not hold are reset */
void CAIPlayerSlotTable::Load(CMemStream &stream)
{
    stream.ReadDwordExpect(kSaveTag);
    int count = static_cast<int>(stream.ReadIndex(0, kSlotCount));
    int i = 0;
    for (; i < count; i++)
        slots[i].Load(stream);
    for (; i < kSlotCount; i++)
        slots[i].Reset();
}

/* 0x50F630 */
void CAIPlayerSlotTable::Save(CMemStream &stream)
{
    stream.WriteTag(kSaveTag);
    stream << kSlotCount;
    for (Slot &slot : slots)
        slot.Save(stream);
}

void CC_THISCALL S4R_CAIPlayerSlotTable_SlotReset(CAIPlayerSlotTable::Slot *self) { self->Reset(); }
void CC_THISCALL S4R_CAIPlayerSlotTable_SlotLoad(CAIPlayerSlotTable::Slot *self, CMemStream *stream) { self->Load(*stream); }
void CC_THISCALL S4R_CAIPlayerSlotTable_SlotSave(CAIPlayerSlotTable::Slot *self, CMemStream *stream) { self->Save(*stream); }
void CC_THISCALL S4R_CAIPlayerSlotTable_Reset(CAIPlayerSlotTable *self) { self->Reset(); }
void CC_THISCALL S4R_CAIPlayerSlotTable_Load(CAIPlayerSlotTable *self, CMemStream *stream) { self->Load(*stream); }
void CC_THISCALL S4R_CAIPlayerSlotTable_Save(CAIPlayerSlotTable *self, CMemStream *stream) { self->Save(*stream); }

}
