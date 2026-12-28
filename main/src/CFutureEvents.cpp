/**
 * @file CFutureEvents.cpp
 * @brief CFutureEvents (global namespace): the destructor, the record list, the expiry sweep and the scheduling.
 */

/*
 * CFutureEvents.cpp - the deleting destructor of CFutureEvents (0x4A48A0). The body (0x4A48D0) stores the vtable 0x5D6FE0.
 * The original computes the store address as (this == 4 ? 0 : this), a compiled null check on the pointer adjustment; the
 * rebuild stores at this directly, which differs only for the impossible object address 4, where the original faults.
 * The block freed is this-4, and the destructor returns the block address on both paths.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "CFutureEvents.hpp"
#include "engine/bbsupport/CBBException.hpp"
#include "game/CGameClock.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/roles/settlers/PriestSpellEvent_4B7850.hpp"
#include "io/stream/CMemStream.hpp"

/* the base vtable stored by the body (the same as CLogic's base vtable) */
#define VTBL_CFutureEvents_Base ((const void *)EXE_ADDRESS(0x005D6FE0))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))
/* the tick is game::CGameClock::Instance().GetTick(), which reads the dword at +0x20
 * of the object whose pointer is at 0xA32A04 */
/* the kinds below this have an expiry handler (FutureEventKind) */
#define FUTURE_HANDLED_KINDS 10

void CFutureEvents::DtorBody()
{
    vtable = VTBL_CFutureEvents_Base;
}

void *CFutureEvents::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    void *block = reinterpret_cast<uint8_t *>(this) - 4;
    if (flags & 1)
        OPERATOR_DELETE(block);
    return block;
}

void *CC_THISCALL S4R_CFutureEvents_DeletingDestructor(CFutureEvents *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4A4950 (thiscall, two stack arguments, ret 8): only the low words of the arguments are used. The old next of `after` is
 * read before any store, as in the original. */
void CFutureEvents::InsertAfter(uint32_t after, uint32_t node)
{
    const uint16_t a = static_cast<uint16_t>(after);
    const uint16_t n = static_cast<uint16_t>(node);
    Record &nodeRec = Rec(n);
    Record &afterRec = Rec(a);
    nodeRec.prev = a;
    const uint16_t old = afterRec.next;
    nodeRec.next = old;
    afterRec.next = n;
    if (old != 0)
        Rec(old).prev = n;
}

void CC_THISCALL S4R_CFutureEvents_InsertAfter(CFutureEvents *self, uint32_t after, uint32_t node)
{
    self->InsertAfter(after, node);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A49A0 (thiscall, one stack argument, ret 4): the record address uses the full index, the link words are 16-bit. A zero
 * prev or next word means no neighbour. */
void CFutureEvents::UnlinkRecord(uint32_t index)
{
    Record &rec = Rec(index);
    const uint16_t prev = rec.prev;
    const uint16_t next = rec.next;
    if (prev != 0)
        Rec(prev).next = next;
    if (next != 0)
        Rec(next).prev = prev;
    rec.prev = 0;
    rec.next = 0;
}

void CC_THISCALL S4R_CFutureEvents_UnlinkRecord(CFutureEvents *self, uint32_t index)
{
    self->UnlinkRecord(index);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A4A90 (thiscall, no stack argument, ret): see the header. The chain walk is the original's; the record fields are read
 * by name, and the expiry handler gets the record's address as before. */
void CFutureEvents::Sweep()
{
    isSweeping = 1;
    usedCount = -1;
    const uint32_t now = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    const uint32_t slot = now & 0x1F;
    uint16_t cur = BucketHead(slot);
    if (cur == 0) {
        isSweeping = 0;
        return;
    }
    for (;;) {
        Record &rec = Rec(cur);
        const uint16_t objId = rec.objectId;
        bool expire;
        /* the object's dword +4 (0 when the id has no object) must equal the record's objectStamp when the id is set */
        const game::simulation::ObjectBase *obj = (objId != 0) ? game::simulation::CObjectList::Instance()[objId] : nullptr;
        const uint32_t objWord = (obj != nullptr) ? static_cast<uint32_t>(obj->serial) : 0u;
        if (objId != 0 && objWord != rec.objectStamp) {
            expire = true;
        } else if (rec.dueTick > now) {
            expire = false;
        } else {
            const uint8_t kind = rec.kind;
            if (kind < FUTURE_HANDLED_KINDS)
                reinterpret_cast<void(CC_THISCALL *)(void *)>(ExpireHandlers()[kind])(&rec);
            expire = true;
        }
        const uint16_t next = rec.next;
        if (expire) {
            rec.kind = 0;
            UnlinkRecord(cur);
            InsertAfter(FreeSentinelRecord, cur);
        }
        cur = next;
        if (cur == 0)
            break;
    }
    isSweeping = 0;
}

void CC_THISCALL S4R_CFutureEvents_Sweep(CFutureEvents *self)
{
    self->Sweep();
    S4R_NO_TAIL_JUMP();
}

/* 0x4A4A00 (thiscall, five stack arguments, ret 0x14): see the header. The record's kind byte takes the low byte of kind. */
bool CFutureEvents::Schedule(FutureEventKind kind, uint32_t delay, uint32_t objectId, uint32_t firstValue, uint32_t secondValue)
{
    usedCount = -1;
    if (kind == FutureEventKind::None)
        return false;
    const uint16_t head = FreeHead();
    if (head == 0)
        return false;
    const uint32_t dueTick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick()) + delay;
    UnlinkRecord(head);
    InsertAfter(FirstBucketRecord + (dueTick & 0x1Fu), head);
    Record &rec = Rec(head);
    /* the object's dword +4 (0 when the id has no object or the id is 0) */
    uint32_t objectStamp = 0;
    if (objectId != 0) {
        const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[objectId];
        if (obj != nullptr)
            objectStamp = static_cast<uint32_t>(obj->serial);
    }
    rec.kind = static_cast<uint8_t>(kind);  /* the low byte only, as in the original */
    rec.objectId = static_cast<uint16_t>(objectId);
    rec.objectStamp = objectStamp;
    rec.dueTick = dueTick;
    rec.arg4 = firstValue;
    rec.arg5 = secondValue;
    return true;
}

bool CC_THISCALL S4R_CFutureEvents_Schedule(CFutureEvents *self, FutureEventKind kind, uint32_t delay, uint32_t objectId, uint32_t firstValue, uint32_t secondValue)
{
    const bool r = self->Schedule(kind, delay, objectId, firstValue, secondValue);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4A4B40 (thiscall, no stack argument, ret): see the header. A record with kind 0 is free. */
int32_t CFutureEvents::Compact()
{
    if (usedCount >= 0)
        return usedCount;
    /* the count of event records in use is the highest used index hi less the first event index minus one */
    auto ended = [this](uint32_t hi) {
        usedCount = static_cast<int32_t>(hi) - static_cast<int32_t>(FirstEventRecord - 1);
        return usedCount;
    };

    /* hi: from the last event record down to a used record */
    uint32_t hi = LastEventRecord;
    while (Rec(hi).kind == 0) {
        --hi;
        if (hi < FirstEventRecord) {
            usedCount = 0;
            return 0;
        }
    }

    uint32_t lo = FirstEventRecord;
    for (;;) {
        /* lo: from the current lo up to a free record; the walk ends when lo meets hi */
        if (Rec(lo).kind != 0) {
            do {
                ++lo;
                if (lo >= hi)
                    return ended(hi);
            } while (Rec(lo).kind != 0);
        }
        /* hi: down to a used record; the walk ends when lo meets hi */
        if (Rec(hi).kind == 0) {
            do {
                --hi;
                if (lo >= hi)
                    return ended(hi);
            } while (Rec(hi).kind == 0);
        }
        UnlinkRecord(lo);
        UnlinkRecord(hi);
        const uint32_t slot = Rec(hi).dueTick & 0x1Fu;
        /* the used record moves into the free slot (its 24 bytes), and its old place is cleared */
        Rec(lo) = Rec(hi);
        Rec(hi) = Record{};
        InsertAfter(FreeSentinelRecord, hi);
        InsertAfter(FirstBucketRecord + slot, lo);
        --hi;
    }
}

int32_t CC_THISCALL S4R_CFutureEvents_Compact(CFutureEvents *self)
{
    const int32_t r = self->Compact();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4A48F0 (thiscall, no stack argument, ret): see the header. */
void CFutureEvents::Init()
{
    for (uint32_t i = 0; i < RecordCount; ++i)
        records[i] = Record{};
    isSweeping = 0;
    usedCount = -1;
    FreeHead() = FirstEventRecord;
    Rec(FirstEventRecord).prev = FreeSentinelRecord;
    Rec(FirstEventRecord).next = FirstEventRecord + 1;
    for (uint32_t i = FirstEventRecord + 1; i < LastEventRecord; ++i) {
        Rec(i).prev = static_cast<uint16_t>(i - 1);
        Rec(i).next = static_cast<uint16_t>(i + 1);
    }
    Rec(LastEventRecord).prev = static_cast<uint16_t>(LastEventRecord - 1);
}

void CC_THISCALL S4R_CFutureEvents_Init(CFutureEvents *self)
{
    self->Init();
    S4R_NO_TAIL_JUMP();
}

/* 0x4A4850 (thiscall, no stack argument, ret; returns this): see the header. The listing stores 0x5D6FE0 at +4 first and then
 * overwrites it, so only the final vptrs are written here. The exception frame of the original guards the body only; Init
 * cannot throw, so the frame has no effect on this path. */
CFutureEvents *CFutureEvents::Construct()
{
    vtable = reinterpret_cast<const void *>(EXE_ADDRESS(0x005D71A8));
    subObjectVtable = EXE_ADDRESS(0x005D71A0);
    Init();
    return this;
}

CFutureEvents *CC_THISCALL S4R_CFutureEvents_Construct(CFutureEvents *self)
{
    CFutureEvents *const constructed = self->Construct();
    S4R_NO_TAIL_JUMP();
    return constructed;
}

/* 0x4A4D90 (thiscall, no stack argument, ret; the name is a guess): the object of objectId gets its flags (flags | arg4) & ~arg5
   when one of the bits 0x3001000 is set. The test on objectId 0 and the flags is the original's; no null test on the object. */
void CFutureEvents::Record::ApplyFlagsToObject()
{
    if (objectId == 0)
        return;
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[objectId];
    uint32_t flags = static_cast<uint32_t>(obj->flags);
    if ((flags & 0x3001000u) == 0)
        return;
    flags = (flags | arg4) & ~arg5;
    obj->flags = static_cast<decltype(obj->flags)>(flags);
}

/* 0x4A4DD0 (thiscall, no stack argument, ret; the name is a guess): when objectId is not 0, arg4 is above 0 (signed) and the object
   has the bits 0x3000000, its vtable slot 7 (+0x1C; NotifyWithValue, 0x472910) is called with (arg4, arg5). The call is through the
   vtable, as the original does. */
void CFutureEvents::Record::NotifyObjectIfFlagged()
{
    if (objectId == 0 || static_cast<int32_t>(arg4) <= 0)
        return;
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[objectId];
    if (obj == nullptr || (static_cast<uint32_t>(obj->flags) & 0x3000000u) == 0)
        return;
    void **vtbl = *reinterpret_cast<void ***>(obj);
    ((void (CC_THISCALL *)(void *, int32_t, int32_t))vtbl[7])(obj, static_cast<int32_t>(arg4), static_cast<int32_t>(arg5));
}

/* 0x4A4E10 (thiscall, no stack argument, ret; the name is a guess): 0x4B7850 (cdecl; objectId, arg4, arg5) is called and its eax is
   what the original returns. */
int32_t CFutureEvents::Record::ForwardToGlobal4B7850()
{
    return S4R_PriestSpellEvent_4B7850(objectId, arg4, arg5);
}

/* 0x4A5350 (expiry handler of kind 5; the listing: the id word at +2 indexes the object table, a null object or a kind other than
   8 returns; otherwise it tail-jumps to CBuilding::Demolish (0x41FA60) with the object as this). The result of Demolish is not kept:
   the only caller, Sweep, discards the handler's eax. */
void CFutureEvents::Record::DemolishBuildingObject()
{
    if (objectId == 0)
        return;
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[objectId];
    if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Building)
        return;
    static_cast<game::simulation::CBuilding *>(obj)->Demolish();
}

/* 0x4A5380 (expiry handler of kind 6): the object of objectId must have kind 2 or 4 and the flag bit 0x2000000, then 0x469EA0 runs on it
   (thiscall, two stack arguments: arg4 first, arg5 second; the listing pushes +0x10 and then +0x0C). */
void CFutureEvents::Record::CallVehicleFlagged469EA0()
{
    if (objectId == 0)
        return;
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[objectId];
    if (obj == nullptr)
        return;
    if (obj->kind != game::simulation::ObjectKind::Vehicle && obj->kind != game::simulation::ObjectKind::VehicleAlt)
        return;
    if ((static_cast<uint32_t>(obj->flags) & 0x2000000u) == 0)
        return;
    S4R_CVehicle_FlaggedEvent(static_cast<game::simulation::CVehicle *>(obj), arg4, arg5);
}

/* 0x4A53D0 (expiry handler of kind 7): CAnimalManager::Instance().CountQuota4(a1, a2, a3, a4) with a1 = the low word of arg4, a2 = its
   high word, a3 = the low word of arg5, a4 = its high word (the listing pushes them in that order; 0x415FE0, thiscall, ret 0x10). */
void CFutureEvents::Record::CountAnimalQuotaAtPoints()
{
    game::animals::CAnimalManager::Instance().CountQuota4(static_cast<uint16_t>(arg4), static_cast<uint16_t>(arg4 >> 16),
                                                          static_cast<uint16_t>(arg5), static_cast<uint16_t>(arg5 >> 16));
}

/* 0x4A4E30 (expiry handler of kind 4). Nothing for a start position outside the map (unsigned compare with the map size). The ring
   table at 0x66E5BC gives the first and last offset of the index (two words; signed compare, nothing when first > last); each offset
   of the table at 0x66E6EC (signed bytes dx at +1, dy at +2 of its 4-byte entry) is added to the position, and 0x4A4EF0(x, y, 3,
   value) is called (Landscape::SpreadTransition) for the tiles that are at least 3 inside the map edge. */
void CFutureEvents::Record::ApplyToRing()
{
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t x = arg4 & 0xFFFFu;
    const uint32_t y = arg4 >> 16;
    if (x >= size || y >= size)
        return;
    const uint32_t index = arg5 & 0xFFFFu;
    const uint32_t value = arg5 >> 16;
    const int32_t first = *reinterpret_cast<const uint16_t *>(EXE_ADDRESS(0x0066E5BCu) + 4u * index);
    const int32_t last = *reinterpret_cast<const uint16_t *>(EXE_ADDRESS(0x0066E5BEu) + 4u * index);
    for (int32_t n = first; n <= last; ++n) {
        const int8_t *offset = reinterpret_cast<const int8_t *>(EXE_ADDRESS(0x0066E6EDu) + 4u * static_cast<uint32_t>(n));
        const uint32_t tileX = x + offset[-1];
        const uint32_t tileY = y + offset[0];
        if (tileX - 3u < size - 6u && tileY - 3u < size - 6u)
            game::map::Landscape::SpreadTransition(static_cast<int32_t>(tileX), static_cast<int32_t>(tileY), 3, static_cast<int32_t>(value));
    }
}

void CC_THISCALL S4R_CFutureEvents_Record_ApplyToRing(CFutureEvents::Record *self)
{
    self->ApplyToRing();
}

void CC_THISCALL S4R_CFutureEvents_Record_DemolishBuildingObject(CFutureEvents::Record *self)
{
    self->DemolishBuildingObject();
}

void CC_THISCALL S4R_CFutureEvents_Record_CallVehicleFlagged469EA0(CFutureEvents::Record *self)
{
    self->CallVehicleFlagged469EA0();
}

void CC_THISCALL S4R_CFutureEvents_Record_CountAnimalQuotaAtPoints(CFutureEvents::Record *self)
{
    self->CountAnimalQuotaAtPoints();
}

void CC_THISCALL S4R_CFutureEvents_Record_ApplyFlagsToObject(CFutureEvents::Record *self)
{
    self->ApplyFlagsToObject();
}

void CC_THISCALL S4R_CFutureEvents_Record_NotifyObjectIfFlagged(CFutureEvents::Record *self)
{
    self->NotifyObjectIfFlagged();
}

int32_t CC_THISCALL S4R_CFutureEvents_Record_ForwardToGlobal4B7850(CFutureEvents::Record *self)
{
    return self->ForwardToGlobal4B7850();
}

/* 0x4A4D70 (vtable slot 7 of 0x5D71A0; thiscall, one stack argument; ret 4): returns 0 */
int32_t CFutureEvents::ReturnZeroSlot7(int32_t unused)
{
    (void)unused;
    return 0;
}

int32_t CC_THISCALL S4R_CFutureEvents_ReturnZeroSlot7(CFutureEvents *self, int32_t unused)
{
    const int32_t result = self->ReturnZeroSlot7(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace {

/* The stream of the save (an archive, not rebuilt yet). Its vtable slots are stdcall members with the stream as the first
 * stack argument. The slots these functions call: 0 reads a block (buffer, count), 1 is called with 0x60000 twice (load only,
 * meaning not known), 2 reads a count, 3 checks a chunk tag, 4 writes a block (buffer, count), 5 writes a count, 6 writes a
 * chunk tag. */
void **StreamSlots(void *stream)
{
    return *static_cast<void ***>(stream);
}

void StreamReadBlock(void *stream, void *buffer, uint32_t count)
{
    reinterpret_cast<io::stream::CMemStream *>(stream)->Read(buffer, count);
}

void StreamReadPair(void *stream, uint32_t a, uint32_t b)
{
    reinterpret_cast<io::stream::CMemStream *>(stream)->ReadIndex(a, b);
}

int32_t StreamReadCount(void *stream)
{
    return static_cast<int32_t>(reinterpret_cast<io::stream::CMemStream *>(stream)->ReadDword());
}

void StreamCheckTag(void *stream, uint32_t tag)
{
    reinterpret_cast<io::stream::CMemStream *>(stream)->ReadDwordExpect(tag);
}

void StreamWriteBlock(void *stream, const void *buffer, uint32_t count)
{
    reinterpret_cast<io::stream::CMemStream *>(stream)->WriteBytes(buffer, count);
}

void StreamWriteCount(void *stream, uint32_t count)
{
    reinterpret_cast<io::stream::CMemStream *>(stream)->WriteDword(count);
}

void StreamWriteTag(void *stream, uint32_t tag)
{
    reinterpret_cast<io::stream::CMemStream *>(stream)->WriteTag(tag);
}

/* the bad-count exit of the load: an exception object with only its vtable (0x5C1B88, the invalid-map exception that the
 * original's 0x404200 writes), thrown with _CxxThrowException (0x5B0280) and the throw info 0x60C650. Does not return. */
struct LoadException {
    const void *vtable;
};

void ThrowLoadError()
{
    LoadException exc = {reinterpret_cast<const void *>(EXE_ADDRESS(0x005C1B88))};
    msvc6::CxxThrowException(&exc, engine::bbsupport::CBBException::ThrowInfo());
}

} /* namespace */

/* 0x4A4D20 (vtable slot 3; stdcall, ret 8): see the header. The stream calls are made in the original's order. */
void CFutureEvents::Save(void *stream)
{
    StreamWriteTag(stream, 0x67127912u);
    StreamWriteCount(stream, 0xFFFFFFFFu);
    StreamWriteCount(stream, 0x60000u);
    StreamWriteBlock(stream, records, 0x60000u);
    StreamWriteTag(stream, 0x75903184u);
}

void CC_STDCALL S4R_CFutureEvents_Save(CFutureEvents *self, void *stream)
{
    self->Save(stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A4C50 (vtable slot 2; stdcall, ret 8): see the header. The original calls Init first, then reads the count:
 * -1 calls slot 1 with 0x60000 twice, then reads the 0x60000 bytes of records; another count from 0 to 0x3FDE reads the
 * 24 * (count + 0x20) bytes of the bucket records (from record 2) and sets the free head to record count + 0x22, when that is
 * below 0x4000 (its prev is the free sentinel). The end tag is read on every path that does not throw. */
void CFutureEvents::Load(void *stream)
{
    Init();
    StreamCheckTag(stream, 0x67127912u);
    const int32_t count = StreamReadCount(stream);
    if (count == -1) {
        usedCount = count;
        StreamReadPair(stream, 0x60000u, 0x60000u);
        StreamReadBlock(stream, records, 0x60000u);
        StreamCheckTag(stream, 0x75903184u);
        return;
    }
    if (count < 0 || count > 0x3FDE) {
        ThrowLoadError();
        return;
    }
    usedCount = count;
    StreamReadBlock(stream, &records[FirstBucketRecord], static_cast<uint32_t>(count) * 24u + 0x300u);
    const uint32_t index = static_cast<uint32_t>(count) + FirstEventRecord;
    if (index < RecordCount) {
        FreeHead() = static_cast<uint16_t>(index);
        Rec(index).prev = static_cast<uint16_t>(FreeSentinelRecord);
    } else {
        FreeHead() = 0;
    }
    StreamCheckTag(stream, 0x75903184u);
}

void CC_STDCALL S4R_CFutureEvents_Load(CFutureEvents *self, void *stream)
{
    self->Load(stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A48E0 (vtable slot 4; thiscall, ret): see the header. The sub-object is entered at &subObjectVtable; its vtable pointer is
 * subObjectVtable, and its slot 0 is called with flags 1. */
void CFutureEvents::DeleteSubobjectAt4()
{
    void *const sub = &subObjectVtable;
    void *const *const subVtable = reinterpret_cast<void *const *>(static_cast<uintptr_t>(subObjectVtable));
    reinterpret_cast<void(CC_THISCALL *)(void *, int32_t)>(subVtable[0])(sub, 1);
}

void CC_THISCALL S4R_CFutureEvents_DeleteSubobjectAt4(CFutureEvents *self)
{
    /* the original returns at once for a null this */
    if (self != nullptr)
        self->DeleteSubobjectAt4();
    S4R_NO_TAIL_JUMP();
}

CFutureEvents *CC_THISCALL S4R_CFutureEvents_DtorBody(CFutureEvents *self) /* 0x4A48D0; the original leaves this in eax */
{
    self->DtorBody();
    return self;
}
