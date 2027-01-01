/*
 * CTaskEntryList.cpp - CTaskEntryList (CTaskEntryList.hpp): the entry add 0x41BAC0 (thiscall, four arguments, ret 0x10) and the
 * sub-record load 0x41BC40 (thiscall, one argument, ret 4). The clear and the walks are in TaskEntryList.cpp.
 */
#include "game/tasks/CTaskEntryList.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"

namespace game::tasks {

/* 0x41BAC0 (thiscall, four stack arguments: flag, pileId, objectId, amount; ret 0x10). The original reads the count (edx) first and
   stores the id word, the amount byte and the flag byte at that entry; then it reads the count again and stores count + 1; then the
   object of the table (0x738A4C, by objectId) gets its slot 17 with (flag, pileId). Bug of the original fixed: it had no
   capacity check; a full list takes no entry and the object is not called. */
void CTaskEntryList::Add(int32_t flag, uint32_t pileId, uint32_t objectId, int32_t amount)
{
    const uint8_t index = count;
    if (index >= sizeof entries / sizeof entries[0])
        return;
    entries[index].SetObjectId(static_cast<uint16_t>(objectId));
    entries[index].amount = static_cast<uint8_t>(amount);
    entries[index].flag = static_cast<uint8_t>(flag);
    count = static_cast<uint8_t>(count + 1);

    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[objectId];
    obj->EntitySlot17(flag, static_cast<int>(pileId)); /* slot 17 */
}

/* 0x41BC40 (thiscall, one stack argument: the stream; ret 4). The version error is the shared ThrowInvalidEntityVersion (the same
   exception info 0x60C650 as CPile's load). The count is the low byte of the short. Bug of the original fixed: it stored any
   count; here the entries past the eighth are read and dropped. */
CTaskEntryList *CTaskEntryList::Load(io::stream::TextReader &stream)
{
    Clear();

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    short countValue = 0;
    stream >> (&countValue);
    const unsigned saved = static_cast<uint8_t>(countValue);
    constexpr unsigned kCapacity = sizeof entries / sizeof entries[0];
    count = static_cast<uint8_t>(saved < kCapacity ? saved : kCapacity);
    for (unsigned i = 0; i < saved; ++i) {
        uint16_t objectId = 0;
        stream >> (&objectId);
        short amountValue = 0;
        stream >> (&amountValue);
        short flagValue = 0;
        stream >> (&flagValue);
        if (i >= kCapacity)
            continue;

        entries[i].SetObjectId(objectId);
        entries[i].amount = static_cast<uint8_t>(amountValue);
        entries[i].flag = static_cast<uint8_t>(flagValue);
    }
    return this;
}

/* 0x41BC10 (thiscall, one stack argument: the object id; ret 4). The original loops over the count (a byte) and compares the word at
   each 4-byte entry, from the first, with the argument; the first match gives its index, else -1. A count above 8 reads past the
   entries, as the original does. */
int32_t CTaskEntryList::FindIndex(uint32_t objectId) const
{
    const Entry *first = entries;
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t id = first[i].ObjectId();
        if (id == objectId)
            return static_cast<int32_t>(i);
    }
    return -1;
}

/* 0x41BB10 (thiscall, one stack argument: the object id; ret 4). The index comes from FindIndex (0x41BC10). The flag and
   the amount are read before the gap is filled, as in the original; the object is called without a NULL check. */
int32_t CTaskEntryList::Remove(uint32_t objectId)
{
    const int32_t index = FindIndex(objectId);
    if (index < 0)
        return 0;

    const uint8_t last = static_cast<uint8_t>(count - 1);
    count = last;
    const uint32_t flag = entries[index].flag;
    const int32_t amount = static_cast<int8_t>(entries[index].amount);
    if (index < static_cast<int32_t>(last))
        entries[index] = entries[last];

    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[objectId];
    obj->EntitySlot17(static_cast<int>(flag), 0); /* slot 17 */
    return amount;
}

/* 0x41BCF0 (thiscall, one stack argument: the stream; ret 4). The writes are those of the original, in its order: the ' ' char, the
   unsigned 1, ' ', then ' ' and the count (int) and ' '. Each entry: ' ', the id (unsigned short), ' ', then ' ', the amount (int,
   signed) and ' ', then ' ', the flag (int) and ' '. The eax left at the ret is not reproduced (see the header). */
void CTaskEntryList::Save(io::stream::TextWriter &stream)
{
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(count) << ' ';
    for (unsigned i = 0; i < count; ++i) {
        stream << ' ' << static_cast<uint16_t>(entries[i].ObjectId()) << ' ';
        stream << ' ' << static_cast<int>(static_cast<int8_t>(entries[i].amount)) << ' ';
        stream << ' ' << static_cast<int>(entries[i].flag) << ' ';
    }
}

}

/* the hook entries */
CC_THISCALL void S4R_CTaskEntryList_Add(game::tasks::CTaskEntryList *self, int32_t flag, uint32_t pileId, uint32_t objectId,
                                        int32_t amount)
{
    self->Add(flag, pileId, objectId, amount);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::tasks::CTaskEntryList *S4R_CTaskEntryList_Load(game::tasks::CTaskEntryList *self, void *stream)
{
    game::tasks::CTaskEntryList *result = self->Load(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_CTaskEntryList_Remove(game::tasks::CTaskEntryList *self, uint32_t objectId)
{
    const int32_t result = self->Remove(objectId);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_CTaskEntryList_FindIndex(game::tasks::CTaskEntryList *self, uint32_t objectId)
{
    const int32_t result = self->FindIndex(objectId);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CTaskEntryList_Save(game::tasks::CTaskEntryList *self, void *stream)
{
    self->Save(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}
