/*
 * CAIPlayerSlotTable.cpp - the AI's player slots; see CAIPlayerSlotTable.hpp.
 */
#include "game/ai/config/CAIConfigIntEx.hpp"
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "io/stream/CMemStream.hpp"

using io::stream::CMemStream;

namespace {
constexpr uint32_t  kDefaultKind = 2;
constexpr uint32_t  kSaveTag = 0xA5967720;

/* the exe's column table holds the addresses of the original's globals; these are the objects, in its order */
typedef game::ai::config::CAIConfigIntEx &(*ColumnSource)();
#define SOURCE(name) &game::ai::config::CAIConfigIntEx::name##Var
constexpr ColumnSource kColumnSources[game::ai::CAIPlayerSlotTable::kRowLength] = {
    SOURCE(AttackMode),
    SOURCE(AttackDelay),
    SOURCE(AttackChancePartial),
    SOURCE(AttackThresholdPartial),
    SOURCE(AttackThresholdTotal),
    SOURCE(SoldierLimitAbsolute),
    SOURCE(SoldierLimitRelative),
    SOURCE(WarmachineMode),
    SOURCE(MagicMode),
    SOURCE(SpellMask),
    SOURCE(SpellFlags),
    SOURCE(DTManaPerSphere),
    SOURCE(DTMaxFarmsBase),
    SOURCE(DTMaxFarmsPerHour),
    SOURCE(DTExtraManaBaseAmount),
    SOURCE(DTExtraManaAmountPerFarm2),
    SOURCE(DTExtraManaDelay),
    SOURCE(DTExtraManaLimit),
    SOURCE(UsePioneers),
    SOURCE(DTManakopterHallDelay),
    SOURCE(DTManakopterDelay),
    SOURCE(DTManakopterLimit),
    SOURCE(DTAttackCheckDelay),
};
#undef SOURCE


const uint32_t *DefaultRow(int row)
{
    return game::ai::CAIPlayerSlotTable::DefaultRows() + row * game::ai::CAIPlayerSlotTable::kRowLength;
}

/* the value clamped to [min, max]: below min is min, else above max is max (the order of the original) */
int32_t Clamp(int32_t value, int32_t min, int32_t max)
{
    if (value < min)
        return min;
    if (value > max)
        return max;
    return value;
}

}

game::ai::config::CAIConfigIntEx &game::ai::CAIPlayerSlotTable::ColumnObject(int column)
{
    return kColumnSources[column]();
}

namespace game::ai {

/* 0x50F430 */
void CAIPlayerSlotTable::Slot::Reset()
{
    kind = kDefaultKind;
    current = rows[kDefaultKind];
    flagBits = 0;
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
    flagBits = loadedValue;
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
    stream << kind << flagBits << kRowLength - 1;
    for (int row = 0; row < kRowCount; row++) {
        for (int i = 0; i < kRowLength; i++)
            stream << rows[row][i];
    }
}

/* 0x50FE40 (ret 0): the default rows. Column i of the four rows comes from ColumnObject(i). Row 0 is
   always 0. Rows 1..3 take the source's values at +0x08, +0x0C and +0x10, clamped to kColumnRanges[i]. The loop is over the 23 columns (the original's bound is inclusive). */
void CAIPlayerSlotTable::InitDefaultRows()
{
    uint32_t *rows = DefaultRows();
    for (int i = 0; i < kRowLength; i++) {
        const ColumnRange &range = kColumnRanges[i];
        const config::CAIConfigIntEx &source = game::ai::CAIPlayerSlotTable::ColumnObject(i);
        int32_t values[kRowCount] = {0, 0, 0, 0};
        values[1] = Clamp(source.m_value, range.min, range.max);
        values[2] = Clamp(source.m_third, range.min, range.max);
        values[3] = Clamp(source.m_fourth, range.min, range.max);
        for (int row = 0; row < kRowCount; row++)
            rows[row * kRowLength + i] = static_cast<uint32_t>(values[row]);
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

/* 0x507980 (stdcall, ret 8): SelectRow. The player test is signed (1 <= player <= 8); the kind test is zero only. */
void CAIPlayerSlotTable::SelectRow(int32_t player, uint32_t kind)
{
    if (kind == 0)
        return;
    if (player < 1 || player > 8)
        return;
    Slot &slot = Instance().slots[player];
    slot.kind = kind;
    slot.current = slot.rows[0] + static_cast<uint32_t>(kRowLength) * kind;
}

void CC_THISCALL S4R_CAIPlayerSlotTable_SlotReset(CAIPlayerSlotTable::Slot *self) { self->Reset(); }
void CC_THISCALL S4R_CAIPlayerSlotTable_SlotLoad(CAIPlayerSlotTable::Slot *self, CMemStream *stream) { self->Load(*stream); }
void CC_THISCALL S4R_CAIPlayerSlotTable_SlotSave(CAIPlayerSlotTable::Slot *self, CMemStream *stream) { self->Save(*stream); }
void CC_THISCALL S4R_CAIPlayerSlotTable_Reset(CAIPlayerSlotTable *self) { self->Reset(); }
void CC_THISCALL S4R_CAIPlayerSlotTable_Load(CAIPlayerSlotTable *self, CMemStream *stream) { self->Load(*stream); }
void CC_THISCALL S4R_CAIPlayerSlotTable_Save(CAIPlayerSlotTable *self, CMemStream *stream) { self->Save(*stream); }
void CC_CDECL S4R_CAIPlayerSlotTable_InitDefaultRows(void) { CAIPlayerSlotTable::InitDefaultRows(); }
void CC_STDCALL S4R_CAIPlayerSlotTable_SelectRow(int32_t player, uint32_t kind) { CAIPlayerSlotTable::SelectRow(player, kind); }

}
