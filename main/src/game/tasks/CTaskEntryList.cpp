/*
 * CTaskEntryList.cpp - CTaskEntryList (CTaskEntryList.hpp): the entry add 0x41BAC0 (thiscall, four arguments, ret 0x10) and the
 * sub-record load 0x41BC40 (thiscall, one argument, ret 4). The clear and the walks are in TaskEntryList.cpp.
 */
#include "game/tasks/CTaskEntryList.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "msvc6_stream.h"

namespace game::tasks {

/* 0x41BAC0 (thiscall, four stack arguments: flag, pileId, objectId, amount; ret 0x10). The original reads the count (edx) first and
   stores the id word, the amount byte and the flag byte at that entry; then it reads the count again and stores count + 1; then the
   object of the table (0x738A4C, by objectId) gets its slot 17 with (flag, pileId). The count is read again after the stores, as in
   the original: when the count is 8 the id word lands on the count byte itself. Bug of the original kept: no capacity check. */
void CTaskEntryList::Add(int32_t flag, uint32_t pileId, uint32_t objectId, int32_t amount)
{
    const uint8_t index = count;
    entries[index].SetObjectId(static_cast<uint16_t>(objectId));
    entries[index].amount = static_cast<uint8_t>(amount);
    entries[index].flag = static_cast<uint8_t>(flag);
    count = static_cast<uint8_t>(count + 1);

    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[objectId];
    ((void (CC_THISCALL *)(void *, int32_t, uint32_t))VFUNC(obj, 17))(obj, flag, pileId);
}

/* 0x41BC40 (thiscall, one stack argument: the stream; ret 4). The version error is the shared ThrowInvalidEntityVersion (the same
   exception info 0x60C650 as CPile's load). The original stores the count (the low byte of the short) at +0x20 before the loop, and
   the loop compares with the count byte again at each step. */
CTaskEntryList *CTaskEntryList::Load(msvc6::IStream &stream)
{
    Clear();

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    short countValue = 0;
    stream >> (&countValue);
    count = static_cast<uint8_t>(countValue);
    for (unsigned i = 0; i < count; ++i) {
        uint16_t objectId = 0;
        stream >> (&objectId);
        entries[i].SetObjectId(objectId);

        short amountValue = 0;
        stream >> (&amountValue);
        entries[i].amount = static_cast<uint8_t>(amountValue);

        short flagValue = 0;
        stream >> (&flagValue);
        entries[i].flag = static_cast<uint8_t>(flagValue);
    }
    return this;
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
    game::tasks::CTaskEntryList *result = self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return result;
}
