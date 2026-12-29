/**
 * @file CTransportShip.cpp
 * @brief CTransportShip: virtual slot 5 (0x468E20), the ship step and the health frame of the transport ship.
 *
 * The ship step 0x467600 is called at its original address (not rebuilt yet). The state word at +0x14 is read after
 * the step, as in the original. The frame byte goes to 0x732CAC; the returned address is 0x732C98.
 */
#include "game/objects/CTransportShip.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/simulation/ObjectByteFields.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/tasks/ObjectTaskDispatch.hpp"
#include "game/objects/DrawRecord.hpp"
#include "engine/IEventEngine.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/info/CVehicleLoadInfo.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CBuilding.hpp"
#include "util/BlockPool.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CCart.hpp"
#include "game/tasks/KeyPairList.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"

using game::simulation::ObjectFlags;
using game::tasks::CEntityEvent;
using game::tasks::DispatchTaskKindA;
using game::tasks::DispatchTaskKindB;

namespace game::simulation {

/* the bit of the state word (field14) that selects the frame store (test ah, 4 = mask 0x400) */
/* the frame byte of the transport ship and the address of the returned result */

game::simulation::DrawRecord *CTransportShip::StepAndDraw()
{
    CShip::StepAndDraw();
    DrawRecord &record = DrawRecord::Instance();
    if (HasFlag(ObjectFlags::SelectedAux))
        record.frame = static_cast<uint8_t>(HealthFrame());
    return &record;
}

}

CC_THISCALL game::simulation::DrawRecord *S4R_CTransportShip_StepAndDraw(game::simulation::CTransportShip *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x467F10 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. CShip::ConstructForLoad (0x467510) runs
   first; its unwind action (state 0) is the ship destructor body (CShip::DestroyShip, 0x467500). Then the byte +0xBD, the dword +0x120 and
   the byte +0x124 are zeroed and the vtable 0x5CA698 is stored. The version must be 1 to 4 (else the invalid-map exception). Every
   version reads the ints +0xA8, +0xAC and +0xB0, the bools +0xB4 and +0xB5, the int +0xB8, the low byte of a short (+0xBC) and eight
   12-byte elements (each read as its count, its word8 and its key). Version 2 then reads the bool +0xBD, version 3 the int +0x120 and
   version 4 the bool +0x124. */
game::simulation::CTransportShip::CTransportShip(msvc6::IStream &stream) : CShip(stream)
{
    /* state 0 of the original's frame, the ship destructor body, is C++'s cleanup of the base */
    signedCountMode = 0;
    targetIdSelector = 0;
    drainCargoRequested = 0;

    unsigned version = 0;
    stream >> (&version);
    if (version < 1u || version > 4u)
        game::persistence::ThrowInvalidEntityVersion();

    stream >> reinterpret_cast<int32_t *>(&objectIdA8);
    stream >> reinterpret_cast<int32_t *>(&objectIdAC);
    stream >> reinterpret_cast<int32_t *>(&targetPoint);
    stream >> reinterpret_cast<bool *>(&pendingTaskOnIdAc);
    stream >> reinterpret_cast<bool *>(&pendingSecondaryTasks);
    stream >> reinterpret_cast<int32_t *>(&loadState);
    short kind = 0;
    stream >> (&kind);
    kindByteBC = static_cast<uint8_t>(kind);
    for (TransportCargo &slot : cargo) {
        stream >> reinterpret_cast<int32_t *>(&slot.count);
        stream >> reinterpret_cast<int32_t *>(&slot.word8);
        stream >> reinterpret_cast<int32_t *>(&slot.key);
    }
    if (version >= 2u)
        stream >> reinterpret_cast<bool *>(&signedCountMode);
    if (version >= 3u)
        stream >> reinterpret_cast<int32_t *>(&targetIdSelector);
    if (version >= 4u)
        stream >> reinterpret_cast<bool *>(&drainCargoRequested);
}

/* 0x467ED0 (slot 0): mov eax, [0x62C30C]; ret. The argument is not used. */
uint32_t game::simulation::CTransportShip::ReadGlobal62C30C()
{
    return Global62C30C();
}

/* 0x467F10 (thiscall, one argument: the stream; ret 4; returns this): the thunk of ConstructForLoad */
game::simulation::CTransportShip *CC_THISCALL S4R_CTransportShip_ConstructForLoad(game::simulation::CTransportShip *self, void *stream)
{
    game::simulation::CTransportShip *const result = new (self) game::simulation::CTransportShip(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

uint32_t CC_THISCALL S4R_CTransportShip_ReadGlobal62C30C(game::simulation::CTransportShip *self)
{
    (void)self;
    auto r = game::simulation::CTransportShip::ReadGlobal62C30C();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x467EE0 (slot 2): the deleting destructor: the destructor (as 0x467F00), then the pool free 0x468510 when bit 0 is set. */
game::simulation::CTransportShip *game::simulation::CTransportShip::DeletingDestructor(unsigned flags)
{
    this->CTransportShip::~CTransportShip();
    if (flags & 1u) {
        CTransportShip::operator delete(this);
    }
    return this;
}

void game::simulation::CTransportShip::operator delete(void *block)
{
    util::BlockPool::FreeShipPool(block);
}

game::simulation::CTransportShip *CC_THISCALL S4R_CTransportShip_DeletingDestructor(game::simulation::CTransportShip *self, unsigned flags)
{
    auto r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4682C0 (slot 1): the save side. See CTransportShip.hpp for the field order. Each field is ' ' value ' '. */
void game::simulation::CTransportShip::Write(msvc6::OStream &stream)
{
    CShip::Write(stream);

    stream << ' ' << 4u << ' ';
    stream << ' ' << static_cast<int32_t>(objectIdA8) << ' ';
    stream << ' ' << static_cast<int32_t>(objectIdAC) << ' ';
    stream << ' ' << static_cast<int32_t>(targetPoint) << ' ';
    stream << ' ';
    stream.OutBoolByte(pendingTaskOnIdAc);
    stream << ' ';
    stream << ' ';
    stream.OutBoolByte(pendingSecondaryTasks);
    stream << ' ';
    stream << ' ' << static_cast<int32_t>(loadState) << ' ';
    stream << ' ' << static_cast<int>(kindByteBC) << ' ';

    for (const TransportCargo &slot : cargo) {
        stream << ' ' << static_cast<int32_t>(slot.count) << ' ';
        stream << ' ' << static_cast<int32_t>(slot.word8) << ' ';
        stream << ' ' << static_cast<int32_t>(slot.key) << ' ';
    }

    stream << ' ';
    stream.OutBoolByte(signedCountMode);
    stream << ' ';
    stream << ' ' << static_cast<int32_t>(targetIdSelector) << ' ';
    stream << ' ';
    stream.OutBoolByte(drainCargoRequested);
    stream << ' ';
}

/* 0x468550 (thiscall, one argument; ret 4). See CTransportShip.hpp. The name is a guess. */
uint32_t game::simulation::CTransportShip::SumCountsForKey(uint32_t key)
{
    uint32_t sum = 0;
    for (const TransportCargo &slot : cargo)
    {
        if (slot.key == key)
            sum += slot.count;
    }
    return sum;
}

uint32_t CC_THISCALL S4R_CTransportShip_SumCountsForKey(game::simulation::CTransportShip *self, uint32_t key)
{
    const uint32_t r = self->SumCountsForKey(key);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x468610 (thiscall, two arguments; ret 8). See CTransportShip.hpp. The name is a guess. */
uint32_t game::simulation::CTransportShip::ConsumeCountForKey(uint32_t key, uint32_t amount)
{
    int32_t remaining = static_cast<int32_t>(amount);
    for (TransportCargo &slot : cargo)
    {
        if (slot.key != key)
            continue;
        int32_t count = static_cast<int32_t>(slot.count);
        const int32_t taken = count < remaining ? count : remaining;
        count -= taken;
        slot.count = static_cast<uint32_t>(count);
        if (count == 0)
            slot.key = 0;
        remaining -= taken;
    }
    if (this->HasFlag(ObjectFlags::SelectedAux))
        CallNoOpSlot37(1);
    return static_cast<uint32_t>(remaining);
}

/* 0x468580 (thiscall, two arguments; ret 8; returns the amount left). See CTransportShip.hpp. The name is a guess. */
uint32_t game::simulation::CTransportShip::AddCountForKey(uint32_t key, uint32_t amount)
{
    int32_t remaining = static_cast<int32_t>(amount);
    for (TransportCargo &slot : cargo)
    {
        if (slot.key != key)
            continue;
        const int32_t count = static_cast<int32_t>(slot.count);
        const int32_t room = 8 - count;
        if (room == 0)
            continue;
        const int32_t taken = room < remaining ? room : remaining;
        slot.count = static_cast<uint32_t>(count + taken);
        remaining -= taken;
    }
    if (remaining != 0)
    {
        for (TransportCargo &slot : cargo)
        {
            if (slot.key != 0 || remaining == 0)
                continue;
            const int32_t taken = remaining > 8 ? 8 : remaining;
            slot.count = static_cast<uint32_t>(static_cast<int32_t>(slot.count) + taken);
            slot.key = key;
            remaining -= taken;
        }
    }
    if (this->HasFlag(ObjectFlags::SelectedAux))
        CallNoOpSlot37(1);
    return static_cast<uint32_t>(remaining);
}

/* 0x4687A0 (thiscall, one argument: the key; ret 4; returns bool). See CTransportShip.hpp. */
bool game::simulation::CTransportShip::HasCountForKey(uint32_t key)
{
    for (const TransportCargo &slot : cargo)
    {
        if (static_cast<int32_t>(slot.count) > 0 && slot.key == key)
            return true;
    }
    return false;
}

/* 0x4686B0 (thiscall, one argument: the key; ret 4; returns the room in eax). See CTransportShip.hpp. The name is a guess. */
int32_t game::simulation::CTransportShip::RoomForKey(uint32_t key)
{
    int32_t room = 0;
    for (const TransportCargo &slot : cargo)
    {
        if (slot.key != key)
            continue;
        const int32_t freeRoom = 8 - static_cast<int32_t>(slot.count);
        if (freeRoom > 0)
            room += freeRoom;
    }
    return room;
}

/* 0x468E50 (thiscall, one argument: the flag byte; ret 4). See CTransportShip.hpp. */
void game::simulation::CTransportShip::SetFlagBD(uint8_t flag)
{
    signedCountMode = flag;
    if (flag == 0)
    {
        targetIdSelector = 0;
        return;
    }
    RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    if (targetIdSelector == 0 || targetIdSelector == 2)
        targetIdSelector = 1;
    else if (targetIdSelector == 1)
        targetIdSelector = 2;
}

uint32_t CC_THISCALL S4R_CTransportShip_AddCountForKey(game::simulation::CTransportShip *self, uint32_t key, uint32_t amount)
{
    const uint32_t r = self->AddCountForKey(key, amount);
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CTransportShip_HasCountForKey(game::simulation::CTransportShip *self, uint32_t key)
{
    const bool r = self->HasCountForKey(key);
    S4R_NO_TAIL_JUMP();
    return r;
}

int32_t CC_THISCALL S4R_CTransportShip_RoomForKey(game::simulation::CTransportShip *self, uint32_t key)
{
    const int32_t r = self->RoomForKey(key);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CTransportShip_SetFlagBD(game::simulation::CTransportShip *self, uint8_t flag)
{
    self->SetFlagBD(flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x468780 (thiscall, no arguments; returns bool). See CTransportShip.hpp. The name is a guess. */
bool game::simulation::CTransportShip::HasAnyCount()
{
    for (const TransportCargo &slot : cargo)
    {
        if (slot.count != 0)
            return true;
    }
    return false;
}

uint32_t CC_THISCALL S4R_CTransportShip_ConsumeCountForKey(game::simulation::CTransportShip *self, uint32_t key, uint32_t amount)
{
    const uint32_t r = self->ConsumeCountForKey(key, amount);
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CTransportShip_HasAnyCount(game::simulation::CTransportShip *self)
{
    const bool r = self->HasAnyCount();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x468670 (thiscall, one argument: the key; ret 4; returns bool). See CTransportShip.hpp. The name is a guess.
   Each element: key 0 answers true; a key equal to the argument answers true when 8 - count is positive (the signed result of the
   subtraction is tested, as the original's test of the sign flag does). */
bool game::simulation::CTransportShip::CanAcceptKey(uint32_t key)
{
    for (const TransportCargo &slot : cargo)
    {
        if (slot.key == 0)
            return true;
        if (slot.key == key && static_cast<int32_t>(8u - slot.count) > 0)
            return true;
    }
    return false;
}

bool CC_THISCALL S4R_CTransportShip_CanAcceptKey(game::simulation::CTransportShip *self, uint32_t key)
{
    const bool r = self->CanAcceptKey(key);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x468710 (thiscall, no arguments; ret 0; returns bool). See CTransportShip.hpp. The name is a guess. The byte +0xBD picks the
   scan: nonzero adds the signed counts and counts the positive ones; zero needs every key nonzero and 8 - count not positive. */
bool game::simulation::CTransportShip::IsLoadFull()
{
    if (signedCountMode != 0)
    {
        int32_t total = 0;
        int32_t positives = 0;
        for (const TransportCargo &slot : cargo)
        {
            const int32_t count = static_cast<int32_t>(slot.count);
            if (count > 0)
                ++positives;
            total += count;
            if (total >= 0x10)
                return true;
            if (positives >= 2)
                return true;
        }
        return false;
    }
    for (const TransportCargo &slot : cargo)
    {
        if (slot.key == 0)
            return false;
        if (static_cast<int32_t>(8u - slot.count) > 0)
            return false;
    }
    return true;
}

bool CC_THISCALL S4R_CTransportShip_IsLoadFull(game::simulation::CTransportShip *self)
{
    const bool r = self->IsLoadFull();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x468A60 (thiscall, no arguments; ret 0). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::DrainAllKeys()
{
    for (uint32_t key = 0; key < 0x2B; ++key)
    {
        const uint32_t total = SumCountsForKey(key);
        if (total != 0)
            ConsumeCountForKey(key, total);
    }
    this->RemoveFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
}

/* 0x468A40 (thiscall, no arguments; ret 0). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::DrainIfAnyCount()
{
    if (HasAnyCount())
        DrainAllKeys();
}

void CC_THISCALL S4R_CTransportShip_DrainAllKeys(game::simulation::CTransportShip *self)
{
    self->DrainAllKeys();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTransportShip_DrainIfAnyCount(game::simulation::CTransportShip *self)
{
    self->DrainIfAnyCount();
    S4R_NO_TAIL_JUMP();
}

/* 0x468D60 (virtual slot 37, ret 4). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::SendCargoEvent(bool alt)
{
    game::info::CVehicleLoadInfo &info = game::info::CVehicleLoadInfo::Instance();
    uint8_t *record = reinterpret_cast<uint8_t *>(&info);
    /* 0x794389: the byte at record +0xF9, cleared first (its name is not known) */
    record[0xF9] = 0;
    info.firstDword = 0x16;
    for (uint32_t k = 0; k < 8; ++k)
    {
        *reinterpret_cast<uint32_t *>(record + 0x08 + 12 * k) = cargo[k].key;
        *reinterpret_cast<uint32_t *>(record + 0x0C + 12 * k) = cargo[k].count;
    }
    engine::IEventEngine *events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(alt ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&info)));
    events->SendAMessage(ev);
}

void CC_THISCALL S4R_CTransportShip_SendCargoEvent(game::simulation::CTransportShip *self, bool alt)
{
    self->SendCargoEvent(alt);
    S4R_NO_TAIL_JUMP();
}

static game::simulation::ObjectBase *TransportObjectOfId(uint32_t id);

/* 0x4687F0 (thiscall, no arguments; ret 0). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::RunSecondaryDispatch()
{
    typedef void(CC_THISCALL *Fn1)(void *, uint32_t);
    typedef void(CC_THISCALL *Fn2)(void *, uint32_t, uint32_t);

    const uint32_t id = this->id;

    if (objectIdA8 != 0) {
        game::simulation::ObjectBase *obj = TransportObjectOfId(objectIdA8);
        if (obj != nullptr && obj->kind != game::simulation::ObjectKind::Building)
            obj = nullptr;
        /* with a null object this reads the role (+0x58) as the original does (a fault on Windows) */
        void *target = static_cast<game::simulation::CBuilding *>(obj)->role;
        reinterpret_cast<Fn2>(static_cast<uintptr_t>(0x0043D230u))(target, id, 1u);
    }
    reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x004687D0u))(this, 0u);

    const uint32_t idB = objectIdAC;
    if (idB != 0) {
        game::simulation::ObjectBase *objB = TransportObjectOfId(idB);
        if (objB != nullptr && objB->kind == game::simulation::ObjectKind::Building) {
            reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x004688A0u))(this, 0u);
            reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x004687D0u))(this, idB);
            void *target = static_cast<game::simulation::CBuilding *>(objB)->role;
            S4R_KeyPairList_Add(target, id, 1u, static_cast<uint32_t>(signedCountMode)); /* 0x43CFC0 (the bool result is not used) */
            PostPositionOfIdA8();
            return;
        }
        DrainIfAnyCount();
    }
    reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x00468BC0u))(this, 0u);
    ResetSecondaryDispatch();
}

void CC_THISCALL S4R_CTransportShip_RunSecondaryDispatch(game::simulation::CTransportShip *self)
{
    self->RunSecondaryDispatch();
    S4R_NO_TAIL_JUMP();
}

/* 0x468AC0 (thiscall, no arguments; ret 0; not virtual). See CTransportShip.hpp. The name is a guess. The dword at +0xB0 is read
   before DrainIfAnyCount (0x468A40) runs. The position event is CCart::PostPositionEvent (0x46AB60, rebuilt in CCart.cpp), which the
   original also runs on the ship; the flag argument of 0x46AB60 is not read. A null ship crashes on its +0xB0, as the original does.
   The eax left at the ret is 0: SetIdAC(0) is the last call that sets it, and the flag store does not touch eax. */
uint32_t game::simulation::CTransportShip::ResetSecondaryDispatch()
{
    const uint32_t point = targetPoint;
    DrainIfAnyCount();
    reinterpret_cast<game::simulation::CCart *>(this)->PostPositionEvent(static_cast<int32_t>(point & 0xFFFFu),
                                                                          static_cast<int32_t>(point) >> 16);
    game::simulation::SetByteB4(this, 0u);
    game::simulation::SetByteB5(this, 0u);
    SetIdA8(0u);
    SetIdAC(0u);
    drainCargoRequested = 1;
    return 0;
}

uint32_t CC_THISCALL S4R_CTransportShip_ResetSecondaryDispatch(game::simulation::CTransportShip *self)
{
    const uint32_t result = self->ResetSecondaryDispatch();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4689F0 (thiscall, no arguments; ret 0; not virtual). See CTransportShip.hpp. The point is read before the two byte stores, as the
   original does (the byte stores do not change the object's point). */
void game::simulation::CTransportShip::PostPositionOfIdA8()
{
    if (objectIdA8 == 0)
        return;

    game::simulation::ObjectBase *obj = TransportObjectOfId(objectIdA8);
    if (obj != nullptr && obj->kind != game::simulation::ObjectKind::Building)
        obj = nullptr;
    /* with a null object this reads address 0x50 (a fault on Windows), as the original does */
    const int32_t point = static_cast<game::simulation::CBuilding *>(obj)->point50;
    game::simulation::SetByteB4(this, 0u);
    game::simulation::SetByteB5(this, 1u);
    reinterpret_cast<game::simulation::CCart *>(this)->PostPositionEvent(static_cast<int32_t>(static_cast<uint32_t>(point) & 0xFFFFu),
                                                                          point >> 16);
}

void CC_THISCALL S4R_CTransportShip_PostPositionOfIdA8(game::simulation::CTransportShip *self)
{
    self->PostPositionOfIdA8();
    S4R_NO_TAIL_JUMP();
}

/* 0x468A90 (thiscall, one argument: the id; ret 4; not virtual). See CTransportShip.hpp. The table entry is read without the zero check of
   TransportObjectOfId, as the original does; the point is stored only for an object of kind 8. */
void game::simulation::CTransportShip::SetPointB0FromObject(uint32_t id)
{
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
    if (obj != nullptr && obj->kind == game::simulation::ObjectKind::Building)
        targetPoint = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(obj)->point4C);
}

void CC_THISCALL S4R_CTransportShip_SetPointB0FromObject(game::simulation::CTransportShip *self, uint32_t id)
{
    self->SetPointB0FromObject(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x4688C0 (thiscall, no arguments; ret 0). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::ClearSecondaryIdAndDispatch()
{
    typedef void(CC_THISCALL *Fn1)(void *, uint32_t);
    typedef void(CC_THISCALL *Fn2)(void *, uint32_t, uint32_t);

    const uint32_t id = objectIdAC;
    reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x004688A0u))(this, 0u);
    if (pendingTaskOnIdAc == 0)
        return;

    /* the table entry is read without the zero check of TransportObjectOfId, as the original does */
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
    if (obj != nullptr && obj->kind != game::simulation::ObjectKind::Building)
        obj = nullptr;
    /* with a null object this reads the role (+0x58) as the original does (a fault on Windows) */
    void *target = static_cast<game::simulation::CBuilding *>(obj)->role;
    const uint32_t idWord = id;
    reinterpret_cast<Fn2>(static_cast<uintptr_t>(0x0043D230u))(target, idWord, 1u);
    reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x00468BC0u))(this, 0u);
    ResetSecondaryDispatch();
}

void CC_THISCALL S4R_CTransportShip_ClearSecondaryIdAndDispatch(game::simulation::CTransportShip *self)
{
    self->ClearSecondaryIdAndDispatch();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTransportShip_Write(game::simulation::CTransportShip *self, msvc6::OStream *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x468D40 (slot 47): CShip::ApplyCurrentRecord at its address (0x4677B0), then the kind byte +0x67 goes to +0xBC. */
void game::simulation::CTransportShip::ApplyCurrentRecordAndCopyKind()
{
    CShip::ApplyCurrentRecord();
    kindByteBC = kindByte;
}

void CC_THISCALL S4R_CTransportShip_ApplyCurrentRecordAndCopyKind(game::simulation::CTransportShip *self)
{
    self->ApplyCurrentRecordAndCopyKind();
    S4R_NO_TAIL_JUMP();
}

/* the two helpers of the event are RunSecondaryDispatch (0x4687F0) and ClearSecondaryIdAndDispatch (0x4688C0) */

/* 0x468CF0 (slot 27): see CTransportShip.hpp. The int at +0xAC is read after the first helper has run, as the original does. */
void game::simulation::CTransportShip::HandleEvent(const CEntityEvent *ev)
{
    if (ev->event == 9 || ev->event == 7) {
        const int32_t a = static_cast<int32_t>(objectIdA8);
        if (ev->data0 == a) {
            RunSecondaryDispatch(); /* 0x4687F0 */
        }
        const int32_t b = static_cast<int32_t>(objectIdAC);
        if (ev->data0 == b) {
            ClearSecondaryIdAndDispatch(); /* 0x4688C0 */
        }
    }
    CShip::HandleEvent(ev);
}

void CC_THISCALL S4R_CTransportShip_HandleEvent(game::simulation::CTransportShip *self, const game::tasks::CEntityEvent *ev)
{
    self->HandleEvent(ev);
    S4R_NO_TAIL_JUMP();
}


namespace {

/* the dword global at 0x5CA4DC added to a ship's timer (timerA4); the same global as CWarShip reads. The name is a guess */
inline const uint32_t &ShipTimerInterval() { static const uint32_t value = 20; return value; }

}

/* 0x468C00 (slot 36): see CTransportShip.hpp. The clock and the interval are read as the original reads them; the kind byte is
   read again after the walk, because the walk can change it (AdvanceWalkResult). */
void game::simulation::CTransportShip::StepTimerAndWalker()
{
    const uint32_t clock = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    const uint32_t timer = timerA4;
    const uint32_t interval = ShipTimerInterval();
    if (timer + interval < clock) {
        const uint32_t id = FindNearbyMarkedObject();
        if (id != 0) {
            AddHealthStep(id);
        }
        timerA4 = clock;
    }

    if (this->HasFlag(ObjectFlags::SelectedAux)) {
        CallNoOpSlot37(1u);
    }

    const uint8_t kind = kindByte;
    if (kind == 6) {
        kindByteBC = 6;
        StepWalk();
    } else if (kind == 0x11) {
        const uint32_t acc = game::simulation::GetDwordB8(this);
        if (acc != 3 && acc != 4) {
            StepWalk();
        }
    } else if (kind == 0x1B) {
        StepRecordRing();
    }

    const uint8_t bc = kindByteBC;
    if (kindByte != bc && bc == 6) {
        DispatchPendingTasks(); /* 0x468930 */
    }
    if (flags64 & 0x40) {
        RunSecondaryDispatch(); /* 0x4687F0 */
    }
    kindByteBC = kindByte;
}

void CC_THISCALL S4R_CTransportShip_StepTimerAndWalker(game::simulation::CTransportShip *self)
{
    self->StepTimerAndWalker();
    S4R_NO_TAIL_JUMP();
}


/* the object of an id: CObjectList has one pointer per id (4 bytes each); an id of 0 gives no object */
static game::simulation::ObjectBase *TransportObjectOfId(uint32_t id)
{
    if (id == 0) {
        return nullptr;
    }
    return game::simulation::CObjectList::Instance()[id];
}

/* 0x468930 (see CTransportShip.hpp): the three task dispatches and the flag helper. The objects are the table entries of the
   three ids; the dispatch takes the object's pointer at +0x58 and the id word at +0x08. */
void game::simulation::CTransportShip::DispatchPendingTasks()
{
    const uint32_t id = this->id;

    if (pendingTaskOnIdAc != 0) {
        game::simulation::ObjectBase *obj = TransportObjectOfId(objectIdAC);
        if (obj != nullptr && obj->kind == game::simulation::ObjectKind::Building) {
            DispatchTaskKindA(static_cast<game::simulation::CBuilding *>(obj)->role, id, 1u);
        }
    }
    if (pendingSecondaryTasks != 0) {
        game::simulation::ObjectBase *objA = TransportObjectOfId(objectIdA8);
        if (objA != nullptr && objA->kind == game::simulation::ObjectKind::Building) {
            DispatchTaskKindA(static_cast<game::simulation::CBuilding *>(objA)->role, id, 1u);
        }
        game::simulation::ObjectBase *objB = TransportObjectOfId(objectIdAC);
        if (objB != nullptr && objB->kind == game::simulation::ObjectKind::Building) {
            DispatchTaskKindB(static_cast<game::simulation::CBuilding *>(objB)->role, id, 1u);
        }
    }
    if (drainCargoRequested != 0) {
        drainCargoRequested = 0;
        DrainIfAnyCount();
    }
}

void CC_THISCALL S4R_CTransportShip_DispatchPendingTasks(game::simulation::CTransportShip *self)
{
    self->DispatchPendingTasks();
    S4R_NO_TAIL_JUMP();
}

/* 0x4687D0 (direct call; thiscall, one argument; ret 4): mov eax, [esp+4]; mov [ecx+0xA8], eax. The id is stored as it is. */
void game::simulation::CTransportShip::SetIdA8(uint32_t value)
{
    objectIdA8 = value;
}

void CC_THISCALL S4R_CTransportShip_SetIdA8(game::simulation::CTransportShip *self, uint32_t value)
{
    self->SetIdA8(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x4688A0 (direct call; thiscall, one argument; ret 4): mov eax, [esp+4]; mov [ecx+0xAC], eax. The id is stored as it is. */
void game::simulation::CTransportShip::SetIdAC(uint32_t value)
{
    objectIdAC = value;
}

void CC_THISCALL S4R_CTransportShip_SetIdAC(game::simulation::CTransportShip *self, uint32_t value)
{
    self->SetIdAC(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x4688B0 (thiscall, no arguments; ret 0; eax = the dword at +0xAC) */
uint32_t game::simulation::CTransportShip::GetObjectIdAC() const
{
    return objectIdAC;
}

uint32_t CC_THISCALL S4R_CTransportShip_GetObjectIdAC(game::simulation::CTransportShip *self)
{
    const uint32_t result = self->GetObjectIdAC();
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game::simulation {

/* 0x467E40 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct. The ship constructor 0x467400 runs first
   on this with the seven arguments (called by address). */
CTransportShip::CTransportShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                               uint32_t finished)
    : CShip(x, static_cast<int32_t>(y), player, id, type, static_cast<int32_t>(heading), finished)
{
    kindByteBC = kindByte;
    signedCountMode = 0;
    targetIdSelector = 0;
    drainCargoRequested = 0;
    for (TransportCargo &element : cargo) {
        element.key = 0;
        element.count = 0;
    }
    objectIdA8 = 0;
    objectIdAC = 0;
    loadState = 0;
    pendingTaskOnIdAc = 0;
    pendingSecondaryTasks = 0;
}

} /* namespace game::simulation */

game::simulation::CTransportShip *CC_THISCALL S4R_CTransportShip_Construct(game::simulation::CTransportShip *self, int32_t x,
                                                                          uint32_t y, uint32_t player, uint32_t id,
                                                                          uint32_t type, uint32_t heading, uint32_t finished)
{
    new (self) game::simulation::CTransportShip(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}

namespace game::simulation {

int CTransportShip::SaveClassId() { return static_cast<int>(ReadGlobal62C30C()); }
void CTransportShip::WriteSaveRecord(msvc6::OStream &stream) { CTransportShip::Write(stream); }
DrawRecord *CTransportShip::UpdateImage() { return CTransportShip::StepAndDraw(); }
void CTransportShip::VirtualHandleEvent(game::tasks::CEntityEvent *event) { CTransportShip::HandleEvent(event); }
void CTransportShip::VirtualStepWalk() { CTransportShip::StepTimerAndWalker(); }
void CTransportShip::VirtualSlot37(uint32_t argument) { SendCargoEvent(static_cast<uint8_t>(argument) != 0); }
void CTransportShip::VirtualApplyCurrentRecord() { ApplyCurrentRecordAndCopyKind(); }

} /* namespace game::simulation */
