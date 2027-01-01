/*
 * CAIAreaTable.cpp - the AI's table at 0x7D8C90; see CAIAreaTable.hpp.
 */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/ai/CAIAreaTable.hpp"
#include "io/stream/CMemStream.hpp"

using io::stream::CMemStream;

namespace game::ai {

/* 0x50AB20 */
void CAIAreaTable::Entry::Load(CMemStream &stream)
{
    stream >> a >> b;
    used = static_cast<int32_t>(stream.ReadDword());
}

/* 0x50AB50 */
void CAIAreaTable::Entry::Save(CMemStream &stream)
{
    stream << a << b << static_cast<uint32_t>(used);
}

/* 0x50AC10 */
void CAIAreaTable::Reset()
{
    highest = 0;
    for (Entry &entry : entries)
        entry = {0, 0, 0};
}

/* 0x50AC50: the entry count must be 16; the highest index is not saved and is counted again */
void CAIAreaTable::Load(CMemStream &stream)
{
    stream.ReadIndex(kEntryCount, kEntryCount);
    for (Entry &entry : entries)
        entry.Load(stream);
    stream.Read(block, sizeof(block));
    Recount();
}

/* 0x50ACA0 */
void CAIAreaTable::Save(CMemStream &stream)
{
    stream << kEntryCount;
    for (Entry &entry : entries)
        entry.Save(stream);
    stream.WriteBytes(block, sizeof(block));
}

/* 0x50ACF0 */
void CAIAreaTable::Recount()
{
    highest = 0;
    for (int i = kEntryCount - 1; i >= 1; i--) {
        if (entries[i].used > 0) {
            highest = i;
            return;
        }
    }
}

void CC_THISCALL S4R_CAIAreaTable_EntryLoad(CAIAreaTable::Entry *self, CMemStream *stream) { self->Load(*stream); }
void CC_THISCALL S4R_CAIAreaTable_EntrySave(CAIAreaTable::Entry *self, CMemStream *stream) { self->Save(*stream); }
void CC_THISCALL S4R_CAIAreaTable_Reset(CAIAreaTable *self) { self->Reset(); }
void CC_THISCALL S4R_CAIAreaTable_Load(CAIAreaTable *self, CMemStream *stream) { self->Load(*stream); }
void CC_THISCALL S4R_CAIAreaTable_Save(CAIAreaTable *self, CMemStream *stream) { self->Save(*stream); }
/* 0x50ABD0 (thiscall, one argument; ret 4): the entry index 1..15 is emptied (index - 1 unsigned below 15, the original's
   test); when the highest index was this entry, the highest is counted again (0x50ACF0). */
void CAIAreaTable::ClearEntry(uint32_t index)
{
    if (index - 1u >= 15u)
        return;
    entries[index] = {0, 0, 0};
    if (highest == static_cast<int32_t>(index))
        Recount();
}

/* 0x50AB80 (thiscall, four arguments, ret 0x10): the order of the original: a used value of 0 or less clears the entry
   (ClearEntry, the original's call), else an index outside 1..15 (index - 1 unsigned from 15 up) changes nothing; otherwise
   entries[index] gets a, b and used, and highest becomes index when index is above it (signed). */
void CAIAreaTable::SetEntry(uint32_t index, uint32_t a, uint32_t b, int32_t used)
{
    if (used <= 0) {
        ClearEntry(index);
        return;
    }
    if (index - 1u >= 15u)
        return;
    Entry &entry = entries[index];
    entry.a = a;
    entry.b = b;
    entry.used = used;
    if (static_cast<int32_t>(index) > highest)
        highest = static_cast<int32_t>(index);
}

void CC_THISCALL S4R_CAIAreaTable_Recount(CAIAreaTable *self) { self->Recount(); }
void CC_THISCALL S4R_CAIAreaTable_ClearEntry(CAIAreaTable *self, uint32_t index)
{
    self->ClearEntry(index);
    S4R_NO_TAIL_JUMP();
}
void CC_THISCALL S4R_CAIAreaTable_SetEntry(CAIAreaTable *self, uint32_t index, uint32_t a, uint32_t b, int32_t used)
{
    self->SetEntry(index, a, b, used);
    S4R_NO_TAIL_JUMP();
}

}
