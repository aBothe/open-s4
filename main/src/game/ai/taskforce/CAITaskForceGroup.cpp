/**
 * @file CAITaskForceGroup.cpp
 * @brief CAITaskForceGroup (namespace game::ai)
 * @details
 *   the owner of the task-force lists: Construct 0x514C90, DtorBody 0x514CC0, ClearAll 0x514D00, AddTaskForce 0x514D30, RemoveTaskForce 0x514D80. CreateTaskForce 0x514CD0 and slots 0 and 1 (the load 0x514DE0 and the save 0x514ED0) are rebuilt at the end of this file.
 *   The vtable is 0x5F762C. The save (slot 1, 0x514ED0, stdcall, ret 8) writes the tags 0xA59E0000, 0xA59E0002, 0xA59E0003, then the member count,
 *   then each member of the eight lists (+0x6C): its subtype, a dword 0, its own save, and its partner index (-1 when none). The list at +0x68 is not saved by the binary.
 *   The load (slot 0, 0x514DE0, stdcall, ret 8) clears the group through ClearAll (0x514D00) and rebuilds the members through the bucket getter 0x514CD0;
 *   the temporary array is allocated with 0x5B0242 and not freed, as in the binary.
 */

/* game/ai/CAITaskForceGroup.cpp - CAITaskForceGroup: constructor, destructor body, the per-type lists */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceGroup.hpp"
#include "game/ai/AIConstants.hpp"
#include "io/stream/CMemStream.hpp"

namespace game::ai::taskforce {

/* 0x514C90: +0x04 = the argument; the counts and the lists start at zero (their initialisers); the vptr is the compiler's */
CAITaskForceGroup::CAITaskForceGroup(uint32_t argument) : arg(argument) {}

/* in-place construction of the owner's member: the constructor on this */
CAITaskForceGroup *CAITaskForceGroup::Construct(uint32_t argument) {
    new (this) CAITaskForceGroup(argument);
    return this;
}

/* 0x514CC0: the lists are cleared (the original's vptr store is the compiler's) */
CAITaskForceGroup::~CAITaskForceGroup() { ClearAll(); }

/* in-place destruction of the owner's member: the destructor on this */
void CAITaskForceGroup::DtorBody() {
    this->CAITaskForceGroup::~CAITaskForceGroup();
}

/* 0x514D00: for each list, the first task force is saved with its next one, then deleted through slot 2 with flag 1
   (the deletion unlinks it again, so the list head changes; the saved next pointer is what the loop follows) */
void CAITaskForceGroup::ClearAll() {
    for (int type = 0; type < kTaskForceTypeCount; ++type) {
        CAITaskForce *node = lists[type];
        while (node) {
            CAITaskForce *next = node->listNext;
            node->CallScalarDtor(1);
            node = next;
        }
    }
}

/* 0x514D30 (one argument, ret 4): the task force is put at the head of the list of its type; the counts follow */
void CAITaskForceGroup::AddTaskForce(CAITaskForce *tf) {
    int type = tf->listIndex;
    tf->listPrev = nullptr;
    tf->owner = this;
    tf->listNext = lists[type];
    if (lists[type])
        lists[type]->listPrev = tf;
    lists[type] = tf;
    ++count;
    ++typeCounts[type];
    ++subtypeCounts[tf->subtype];
}

/* 0x514CD0 (one argument, ret 4): the factory 0x515060 is cdecl with (the group's arg, the type); the new task force is added */
CAITaskForce *CAITaskForceGroup::CreateTaskForce(uint32_t type) {
    CAITaskForce *tf = reinterpret_cast<CAITaskForce *>(S4R_CAITaskForce_CreateForPlayer515060(arg, type));
    if (tf)
        AddTaskForce(tf);
    return tf;
}

/* 0x514D80 (one argument, ret 4): the neighbours are linked to each other (the head when there is no previous one);
   the counts are decremented without a test (no check against zero, as in the original) */
void CAITaskForceGroup::RemoveTaskForce(CAITaskForce *tf) {
    int type = tf->listIndex;
    CAITaskForce *prev = tf->listPrev;
    CAITaskForce *next = tf->listNext;
    if (prev)
        prev->listNext = next;
    else
        lists[type] = next;
    if (next)
        next->listPrev = prev;
    tf->listPrev = nullptr;
    tf->listNext = nullptr;
    tf->owner = nullptr;
    --count;
    --typeCounts[type];
    --subtypeCounts[tf->subtype];
}

} /* namespace game::ai::taskforce */

using game::ai::taskforce::CAITaskForce;
using game::ai::taskforce::CAITaskForceGroup;

/* 0x514C90 */
CAITaskForceGroup *CC_THISCALL S4R_CAITaskForceGroup_Construct(CAITaskForceGroup *self, uint32_t argument) {
    return self->Construct(argument);
}

/* 0x514CC0 */
void CC_THISCALL S4R_CAITaskForceGroup_DtorBody(CAITaskForceGroup *self) {
    self->DtorBody();
}

/* 0x514D00 */
void CC_THISCALL S4R_CAITaskForceGroup_ClearAll(CAITaskForceGroup *self) {
    self->ClearAll();
}

/* 0x514D30 */
void CC_THISCALL S4R_CAITaskForceGroup_AddTaskForce(CAITaskForceGroup *self, CAITaskForce *tf) {
    self->AddTaskForce(tf);
}

/* 0x514CD0 */
CAITaskForce *CC_THISCALL S4R_CAITaskForceGroup_CreateTaskForce(CAITaskForceGroup *self, uint32_t type) {
    CAITaskForce *tf = self->CreateTaskForce(type);
    S4R_NO_TAIL_JUMP();
    return tf;
}

/* 0x514D80 */
void CC_THISCALL S4R_CAITaskForceGroup_RemoveTaskForce(CAITaskForceGroup *self, CAITaskForce *tf) {
    self->RemoveTaskForce(tf);
}

/*
 * 0x514ED0 (slot 1, stdcall, ret 8): the group's save. Writes tag 0xA59E0000, the dword 1, tag 0xA59E0002 and the
 * argument (+0x04), tag 0xA59E0003, then numbers the members of the lists and writes the count. Then, per list, each
 * member: its subtype (+0x08), a dword 0, its own save (its vtable slot 1, stdcall (member, stream)), and the index of its
 * partner (or -1 when there is none, or the partner belongs to another group). Ends with tag 0xA59E0001.
 * The lists are walked from +0x6C, eight of them (the binary does not walk the list at +0x68; see the header).
 * The member index (+0x30) is not a named field yet, so it is read by offset.
 */
namespace {

typedef void (CC_STDCALL *GroupMemberSaveFn)(void *member, io::stream::CMemStream *stream);

template <typename Fn>
Fn GroupVtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} namespace game::ai::taskforce {

/* namespace */

void CAITaskForceGroup::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(0xA59E0000);
    stream << 1;
    stream.WriteTag(0xA59E0002);
    stream << this->arg;
    stream.WriteTag(0xA59E0003);

    char *base = reinterpret_cast<char *>(this);
    game::ai::taskforce::CAITaskForce **lists = reinterpret_cast<game::ai::taskforce::CAITaskForce **>(base + 0x6C);

    /* number the members in list order (+0x30 of each member), counting them */
    uint32_t count = 0;
    for (int list = 0; list < 8; ++list) {
        for (game::ai::taskforce::CAITaskForce *tf = lists[list]; tf; tf = tf->listNext) {
            *reinterpret_cast<uint32_t *>(reinterpret_cast<char *>(tf) + 0x30) = count;
            ++count;
        }
    }
    stream << count;

    /* each member: subtype, 0, its own save, and its partner's index (or -1) */
    for (int list = 0; list < 8; ++list) {
        for (game::ai::taskforce::CAITaskForce *tf = lists[list]; tf; tf = tf->listNext) {
            stream << static_cast<uint32_t>(tf->subtype);
            stream << 0;
            GroupMemberSaveFn memberSave = GroupVtableSlot<GroupMemberSaveFn>(tf, 0x04);
            memberSave(tf, &stream);

            int32_t partnerIndex = -1;
            game::ai::taskforce::CAITaskForce *partner = tf->partner;
            if (partner && partner->owner == this) {
                int32_t index = *reinterpret_cast<int32_t *>(reinterpret_cast<char *>(partner) + 0x30);
                if (index < static_cast<int32_t>(count))
                    partnerIndex = index;
            }
            stream << static_cast<uint32_t>(partnerIndex);
        }
    }

    stream.WriteTag(0xA59E0001);
}

} /* namespace game::ai::taskforce */

/*
 * 0x514DE0 (slot 0, stdcall, ret 8): the group's load, the mirror of the save. Clears the lists (ClearAll), reads tag
 * 0xA59E0000, the check (1, 1), tag 0xA59E0002, the check on the argument (+0x04), tag 0xA59E0003, then the count. For each
 * member: a check (0, 0xD) gives its type, a dword is read and not used, the member is taken from the bucket 0x514CD0
 * (CreateTaskForce, the same address as the bucket getter of the other agents), its own load
 * (its vtable slot 0, stdcall (member, stream)), and a dword gives the index of its partner, which is linked when it is
 * an earlier member. Ends with tag 0xA59E0001. The temporary array of members is not freed (the binary does not free it).
 */
namespace {


typedef void (CC_STDCALL *GroupMemberLoadFn)(void *member, io::stream::CMemStream *stream);

template <typename Fn>
Fn GroupLoadSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} namespace game::ai::taskforce {

/* namespace */

void CAITaskForceGroup::Load(io::stream::CMemStream &stream)
{
    this->ClearAll();
    stream.ReadDwordExpect(0xA59E0000);
    stream.ReadIndex(1, 1);
    stream.ReadDwordExpect(0xA59E0002);
    stream.ReadIndex(this->arg, this->arg);
    stream.ReadDwordExpect(0xA59E0003);

    int32_t count = static_cast<int32_t>(stream.ReadDword());
    if (count > 0) {
        game::ai::taskforce::CAITaskForce **members = static_cast<game::ai::taskforce::CAITaskForce **>(game_new(static_cast<uint32_t>(count) * 4));
        for (int32_t i = 0; i < count; ++i) {
            uint32_t type = stream.ReadIndex(0, 0xD); /* the original pushes 0xD then 0: stack arguments (0, 0xD) */
            stream.ReadDword(); /* read, not used */
            game::ai::taskforce::CAITaskForce *tf = static_cast<game::ai::taskforce::CAITaskForce *>(CreateTaskForce(type));
            members[i] = tf;
            GroupMemberLoadFn memberLoad = GroupLoadSlot<GroupMemberLoadFn>(tf, 0x00);
            memberLoad(tf, &stream);

            int32_t partnerIndex = static_cast<int32_t>(stream.ReadDword());
            if (partnerIndex >= 0 && partnerIndex < i) {
                game::ai::taskforce::CAITaskForce *partner = members[partnerIndex];
                if (partner) {
                    tf->partner = partner;
                    partner->partner = tf;
                }
            }
        }
    }

    stream.ReadDwordExpect(0xA59E0001);
}

} /* namespace game::ai::taskforce */

/* 0x514DE0: thunk to CAITaskForceGroup::Load */
void CC_STDCALL S4R_CAITaskForceGroup_Load(game::ai::taskforce::CAITaskForceGroup *self, io::stream::CMemStream *stream)
{
    self->CAITaskForceGroup::Load(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x514ED0: thunk to CAITaskForceGroup::Save */
void CC_STDCALL S4R_CAITaskForceGroup_Save(game::ai::taskforce::CAITaskForceGroup *self, io::stream::CMemStream *stream)
{
    self->CAITaskForceGroup::Save(*stream);
    S4R_NO_TAIL_JUMP();
}
