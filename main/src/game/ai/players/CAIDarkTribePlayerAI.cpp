/**
 * @file CAIDarkTribePlayerAI.cpp
 * @brief CAIDarkTribePlayerAI (namespace game::ai): Load (slot 0, 0x50D790) and Save (slot 1, 0x50D840).
 */

/*
 * CAIDarkTribePlayerAI.cpp - the AI of one dark tribe player (CAIDarkTribePlayerAI.hpp). Rebuilt: Load and Save. Calls kept
 * as calls to the original code:
 *   0x50D520  the base's Load (CAIPlayerAI, stdcall: this, stream)
 *   0x50D5E0  the base's Save (CAIPlayerAI, stdcall: this, stream)
 *   0x5103A0  the factory of the list object (cdecl: the secondary base at this-4, the first dword +0x2A8)
 * The stream is called through its vtable as stdcall with the stream first:
 *   vtable +0x04  check a dword with two arguments (stream, a, b); returns the value
 *   vtable +0x08  read a dword (stream)
 *   vtable +0x0C  read a tag (stream, tag)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 * The list object's vtable: +0x14 load (object, stream), +0x18 save (object, stream). The secondary base's vtable +8 is
 * called with ecx = this-4 (a thiscall with no arguments) when no list object is loaded.
 */
#include "s4.h"
#include "game/CBuildingLists.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/ai/players/CAIDarkTribePlayerAI.hpp"
#include "game/ai/players/CAIPlayerAI.hpp"
#include "io/stream/CMemStream.hpp"

#include "game/ai/AIConstants.hpp"

using game::ai::players::CAIDarkTribePlayerAI;

namespace {

const uint32_t kTagBegin = 0xA5911000;
const uint32_t kTagVersion2 = 0xA5911002;
const uint32_t kTagEnd = 0xA5911001;

/* the original code of the base and the factory */
#define FUN_0050D520_BaseLoad   ((void (CC_STDCALL *)(void *self, io::stream::CMemStream *stream))0x0050D520)
#define FUN_0050D5E0_BaseSave   ((void (CC_STDCALL *)(void *self, io::stream::CMemStream *stream))0x0050D5E0)
#define FUN_005103A0_Create     ((void *(CC_CDECL *)(void *secondary, uint32_t value))0x005103A0)

typedef void (CC_STDCALL *PartStreamFn)(void *part, io::stream::CMemStream *stream);
typedef void (CC_THISCALL *ReleaseFn)(void *self);

/* the vtable entry at byteOffset of obj (obj's first dword is its vtable pointer) */
template <typename Fn>
Fn VtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} /* namespace */

namespace game::ai::players {

/* 0x50D790 (ret 8): slot 0, Load. The tag, a version (check 0..2). For a version other than 0 the base is loaded, a tag,
   two dwords (+0x2A8, +0x2AC). For version 2 or more a check (0..1) decides whether one list object is made by the factory
   and loaded. Then the end tag. The secondary base's release runs unless a list object was loaded. */
void CAIDarkTribePlayerAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    const uint32_t version = stream.ReadIndex(0, 2);
    bool releaseSecondary = true;

    if (version != 0) {
        FUN_0050D520_BaseLoad(this, &stream);
        stream.ReadDwordExpect(kTagVersion2);
        stream >> this->value2A8;
        stream >> this->value2AC;

        if (version != 1 && stream.ReadIndex(0, 1) != 0) {
            /* one list object: the secondary base at this-4 is the factory's argument, with the value at +0x2A8 */
            void *secondary = reinterpret_cast<char *>(this) - 4;
            void *object = FUN_005103A0_Create(secondary, this->value2A8);
            this->items[this->count] = object;
            this->count += 1;
            PartStreamFn loadObject = VtableSlot<PartStreamFn>(object, 0x14);
            loadObject(object, &stream);
            releaseSecondary = false;
        }
    }

    stream.ReadDwordExpect(kTagEnd);

    if (releaseSecondary) {
        void *secondary = reinterpret_cast<char *>(this) - 4;
        ReleaseFn release = VtableSlot<ReleaseFn>(secondary, 0x08);
        release(secondary);
    }
}

/* 0x50D840 (ret 8): slot 1, Save. The tag, the dword 2, the base's Save, a tag, the two dwords (+0x2A8, +0x2AC). When the
   first dword and the count are both above zero: the dword 1 and the first list object's save (vtable +0x18); otherwise the
   dword 0. Then the end tag. */
void CAIDarkTribePlayerAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 2;
    FUN_0050D5E0_BaseSave(this, &stream);
    stream.WriteTag(kTagVersion2);
    stream << this->value2A8;
    stream << this->value2AC;

    if (static_cast<int32_t>(this->value2A8) > 0 && this->count > 0) {
        stream << 1;
        void *object = this->items[0];
        PartStreamFn saveObject = VtableSlot<PartStreamFn>(object, 0x18);
        saveObject(object, &stream);
    } else {
        stream << 0;
    }

    stream.WriteTag(kTagEnd);
}

} /* namespace game::ai::players */

/* 0x50D790: thunk to CAIDarkTribePlayerAI::Load */
/* 0x50DA20 (slot 5). The list offsets are those of the original code (see the header): count +0x48, items from +0x4C. */
namespace {
const uint32_t kListCount = 0x48;
const uint32_t kListItems = 0x4C;
/* slot 4 fields not in the header (see CAIDarkTribePlayerAI.hpp): the state, the cell and the two arguments of 0x50DAA0 */
const uint32_t kSlot4State = 0x70;
const uint32_t kSlot4Cell = 0x74;
const uint32_t kSlot4Arg0 = 0x78;
const uint32_t kSlot4Arg1 = 0x7C;
const uint32_t kSlot4Scheduler = 0x1C;
/* the record of the player (AI_PLAYER_RECORD_TABLE + cell * AI_PLAYER_RECORD_STRIDE is a pointer to it): four fields */
/* the integer square root that the original's fsqrt and _ftol give: the truncation of sqrt(n); a negative n gives the
 * x87 indefinite integer 0x80000000 (the NaN case of _ftol) */
int32_t TruncatedSqrt(int32_t n)
{
    if (n < 0) {
        return static_cast<int32_t>(0x80000000u);
    }
    uint32_t value = static_cast<uint32_t>(n);
    uint32_t root = 0;
    uint32_t bit = 1u << 30;
    while (bit > value) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (value >= root + bit) {
            value -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return static_cast<int32_t>(root);
}

const uint32_t kRecordA = 0x38;
const uint32_t kRecordB = 0x3C;
const uint32_t kRecordC = 0x40;
const uint32_t kRecordD = 0x44;
}

void game::ai::players::CAIDarkTribePlayerAI::Slot5()
{
    reinterpret_cast<CAIPlayerAI *>(this)->NoOpSlot5();
    ((void (CC_THISCALL *)(void *))0x0050D380)(this);

    const uint32_t arg = value0C;
    uint32_t result = game::simulation::CBuildingLists::FirstFor(arg, 0x32);
    value2AC = result;
    if (result != 0) {
        value2B0 = 0x32;
    } else {
        result = game::simulation::CBuildingLists::FirstFor(arg, 0x33);
        value2AC = result;
        value2B0 = (result != 0) ? 0x33 : 0;
    }

    if (value2AC != 0) {
        void *obj = ((void *(CC_CDECL *)(void *, uint32_t))0x005103A0)(this, value2AC);
        char *base = reinterpret_cast<char *>(this);
        const uint32_t index = *reinterpret_cast<uint32_t *>(base + kListCount);
        *reinterpret_cast<void **>(base + kListItems + index * 4) = obj;
        *reinterpret_cast<uint32_t *>(base + kListCount) = index + 1;
    }
}

/* 0x50D8E0 (slot 4): the tick gate of the cell record, the call to 0x5096A0, then the tail (see the header). The
 * original's EH frame is not reproduced. The float step is (int)sqrt((double)n), the truncation of the original's fsqrt
 * and _ftol (TruncatedSqrt). */
void game::ai::players::CAIDarkTribePlayerAI::Slot4()
{
    const uint32_t tick = AI_GAME_TICK;
    char *base = reinterpret_cast<char *>(this);

    const bool ready = ((uint8_t (CC_CDECL *)(uint32_t))0x005082F0)(value2AC) != 0;
    if (!ready || ((uint32_t (CC_CDECL *)(uint32_t))0x005083A0)(value2AC) != value0C) {
        ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))0x0050DAA0)(base + kSlot4Cell,
            *reinterpret_cast<uint32_t *>(base + kSlot4Arg0), *reinterpret_cast<uint32_t *>(base + kSlot4Arg1));
        *reinterpret_cast<uint32_t *>(base + kSlot4State) = 0;
        return;
    }

    const char *record = *reinterpret_cast<const char *const *>(
        static_cast<uintptr_t>(AI_PLAYER_RECORD_TABLE) + static_cast<uintptr_t>(value0C) * AI_PLAYER_RECORD_STRIDE);
    const int32_t a = *reinterpret_cast<const int32_t *>(record + kRecordA);
    const int32_t b = *reinterpret_cast<const int32_t *>(record + kRecordB);
    const int32_t c = *reinterpret_cast<const int32_t *>(record + kRecordC);
    const int32_t d = *reinterpret_cast<const int32_t *>(record + kRecordD);

    /* the cadence: the tick is a multiple of 14 * c (unsigned div, the remainder must be zero) */
    const bool cadence = (a > 0 || b > 0) && c > 0
        && (tick % (static_cast<uint32_t>(c) * 14u)) == 0;
    if (cadence && ((int32_t (CC_CDECL *)(uint32_t))0x00509690)(value0C) < d) {
        const int32_t n = ((int32_t (CC_CDECL *)(uint32_t, uint32_t, uint32_t))0x00508AD0)(value0C, 0x31, 1);
        const int32_t f = TruncatedSqrt(n);
        const uint32_t amount = static_cast<uint32_t>(f) * static_cast<uint32_t>(b) + static_cast<uint32_t>(a);
        game::ai::CAIMain::AddToPlayerCounter(value0C, amount);
    }

    /* the tail, also after the cadence test failed */
    const int32_t count = *reinterpret_cast<int32_t *>(base + kListCount);
    if (count > 0) {
        ((void (CC_THISCALL *)(void *))0x00510740)(*reinterpret_cast<void **>(base + kListItems));
    }
    ((void (CC_THISCALL *)(void *))0x0050D0D0)(this);
    ((void (CC_THISCALL *)(void *))0x0050D470)(this);

    void *scheduler = base + kSlot4Scheduler;
    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))VFUNC(scheduler, 1))(scheduler, tick, 0x1FF);
    if (count > 0) {
        void *item = *reinterpret_cast<void **>(base + kListItems);
        ((void (CC_STDCALL *)(void *))VFUNC(item, 1))(item);
    }
}

void CC_STDCALL S4R_CAIDarkTribePlayerAI_Load(CAIDarkTribePlayerAI *self, io::stream::CMemStream *stream)
{
    self->Load(*stream);
}

/* 0x50D840: thunk to CAIDarkTribePlayerAI::Save */
/* 0x50DA20 (slot 5): thunk to CAIDarkTribePlayerAI::Slot5 (thiscall, ret 0) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_Slot5(CAIDarkTribePlayerAI *self)
{
    self->Slot5();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_STDCALL S4R_CAIDarkTribePlayerAI_Save(CAIDarkTribePlayerAI *self, io::stream::CMemStream *stream)
{
    self->Save(*stream);
}

/* 0x50D8E0 (slot 4): thunk to CAIDarkTribePlayerAI::Slot4 (stdcall, the object first, ret 4) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Slot4(CAIDarkTribePlayerAI *self)
{
    self->Slot4();
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
