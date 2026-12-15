/*
 * CAIAreaTable.cpp - the AI's table at 0x7D8C90; see CAIAreaTable.hpp.
 */
#include "s4.h"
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
void CC_THISCALL S4R_CAIAreaTable_Recount(CAIAreaTable *self) { self->Recount(); }

}
