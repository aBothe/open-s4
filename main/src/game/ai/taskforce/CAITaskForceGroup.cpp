/**
 * @file CAITaskForceGroup.cpp
 * @brief CAITaskForceGroup (namespace game::ai)
 * @details
 *   the owner of the task-force lists: Construct 0x514C90, DtorBody 0x514CC0, ClearAll 0x514D00, AddTaskForce 0x514D30, RemoveTaskForce 0x514D80. CreateTaskForce 0x514CD0 and slots 0 and 1 (the load 0x514DE0 and the save 0x514ED0) are rebuilt at the end of this file.
 */

/* game/ai/CAITaskForceGroup.cpp - CAITaskForceGroup: constructor, destructor body, the per-type lists */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceGroup.hpp"
#include "game/ai/AIConstants.hpp"

namespace game::ai::taskforce {

/* 0x514C90: mov [edx], VTBL; the 0x22 dwords after the vtable are zeroed; +0x04 = the argument; returns this */
CAITaskForceGroup *CAITaskForceGroup::Construct(uint32_t argument) {
    vtable = VTBL_CAITaskForceGroup;
    uint32_t *words = reinterpret_cast<uint32_t *>(this);
    for (int i = 1; i < 0x23; ++i)
        words[i] = 0;
    arg = argument;
    return this;
}

/* 0x514CC0: mov [ecx], VTBL; jmp 0x514D00 (the lists are cleared) */
void CAITaskForceGroup::DtorBody() {
    vtable = VTBL_CAITaskForceGroup;
    ClearAll();
}

/* 0x514D00: for each list, the first task force is saved with its next one, then deleted through slot 2 with flag 1
   (the deletion unlinks it again, so the list head changes; the saved next pointer is what the loop follows) */
void CAITaskForceGroup::ClearAll() {
    using ScalarDtorFn = CAITaskForce *(CC_THISCALL *)(CAITaskForce *, uint32_t);
    for (int type = 0; type < kTaskForceTypeCount; ++type) {
        CAITaskForce *node = lists[type];
        while (node) {
            CAITaskForce *next = node->listNext;
            reinterpret_cast<ScalarDtorFn>(VFUNC(node, 2))(node, 1);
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

typedef void (CC_STDCALL *GroupWriteDwordFn)(void *stream, uint32_t value);
typedef void (CC_STDCALL *GroupWriteTagFn)(void *stream, uint32_t tag);
typedef void (CC_STDCALL *GroupMemberSaveFn)(void *member, void *stream);

template <typename Fn>
Fn GroupVtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} namespace game::ai::taskforce {

/* namespace */

void CAITaskForceGroup::Save(void *stream)
{
    GroupWriteTagFn writeTag = GroupVtableSlot<GroupWriteTagFn>(stream, 0x18);
    GroupWriteDwordFn writeDword = GroupVtableSlot<GroupWriteDwordFn>(stream, 0x14);

    writeTag(stream, 0xA59E0000);
    writeDword(stream, 1);
    writeTag(stream, 0xA59E0002);
    writeDword(stream, this->arg);
    writeTag(stream, 0xA59E0003);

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
    writeDword(stream, count);

    /* each member: subtype, 0, its own save, and its partner's index (or -1) */
    for (int list = 0; list < 8; ++list) {
        for (game::ai::taskforce::CAITaskForce *tf = lists[list]; tf; tf = tf->listNext) {
            writeDword(stream, static_cast<uint32_t>(tf->subtype));
            writeDword(stream, 0);
            GroupMemberSaveFn memberSave = GroupVtableSlot<GroupMemberSaveFn>(tf, 0x04);
            memberSave(tf, stream);

            int32_t partnerIndex = -1;
            game::ai::taskforce::CAITaskForce *partner = tf->partner;
            if (partner && partner->owner == this) {
                int32_t index = *reinterpret_cast<int32_t *>(reinterpret_cast<char *>(partner) + 0x30);
                if (index < static_cast<int32_t>(count))
                    partnerIndex = index;
            }
            writeDword(stream, static_cast<uint32_t>(partnerIndex));
        }
    }

    writeTag(stream, 0xA59E0001);
}

} /* namespace game::ai::taskforce */

/*
 * 0x514DE0 (slot 0, stdcall, ret 8): the group's load, the mirror of the save. Clears the lists (ClearAll), reads tag
 * 0xA59E0000, the check (1, 1), tag 0xA59E0002, the check on the argument (+0x04), tag 0xA59E0003, then the count. For each
 * member: a check (0, 0xD) gives its type, a dword is read and not used, the member is taken from the bucket 0x514CD0
 * (AIConstants.hpp names it FUN_00514CD0_Bucket; the same address is the bucket getter of the other agents), its own load
 * (its vtable slot 0, stdcall (member, stream)), and a dword gives the index of its partner, which is linked when it is
 * an earlier member. Ends with tag 0xA59E0001. The temporary array of members is not freed (the binary does not free it).
 */
namespace {

#define FUN_005B0242_Alloc ((void *(CC_CDECL *)(uint32_t))0x005B0242)

typedef uint32_t (CC_STDCALL *GroupCheckFn)(void *stream, uint32_t a, uint32_t b);
typedef uint32_t (CC_STDCALL *GroupReadDwordFn)(void *stream);
typedef void (CC_STDCALL *GroupReadTagFn)(void *stream, uint32_t tag);
typedef void (CC_STDCALL *GroupMemberLoadFn)(void *member, void *stream);

template <typename Fn>
Fn GroupLoadSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} namespace game::ai::taskforce {

/* namespace */

void CAITaskForceGroup::Load(void *stream)
{
    GroupReadTagFn readTag = GroupLoadSlot<GroupReadTagFn>(stream, 0x0C);
    GroupCheckFn check = GroupLoadSlot<GroupCheckFn>(stream, 0x04);
    GroupReadDwordFn readDword = GroupLoadSlot<GroupReadDwordFn>(stream, 0x08);

    this->ClearAll();
    readTag(stream, 0xA59E0000);
    check(stream, 1, 1);
    readTag(stream, 0xA59E0002);
    check(stream, this->arg, this->arg);
    readTag(stream, 0xA59E0003);

    int32_t count = static_cast<int32_t>(readDword(stream));
    if (count > 0) {
        game::ai::taskforce::CAITaskForce **members = static_cast<game::ai::taskforce::CAITaskForce **>(FUN_005B0242_Alloc(static_cast<uint32_t>(count) * 4));
        for (int32_t i = 0; i < count; ++i) {
            uint32_t type = check(stream, 0, 0xD); /* the original pushes 0xD then 0: stack arguments (0, 0xD) */
            readDword(stream); /* read, not used */
            game::ai::taskforce::CAITaskForce *tf = static_cast<game::ai::taskforce::CAITaskForce *>(FUN_00514CD0_Bucket(this, type));
            members[i] = tf;
            GroupMemberLoadFn memberLoad = GroupLoadSlot<GroupMemberLoadFn>(tf, 0x00);
            memberLoad(tf, stream);

            int32_t partnerIndex = static_cast<int32_t>(readDword(stream));
            if (partnerIndex >= 0 && partnerIndex < i) {
                game::ai::taskforce::CAITaskForce *partner = members[partnerIndex];
                if (partner) {
                    tf->partner = partner;
                    partner->partner = tf;
                }
            }
        }
    }

    readTag(stream, 0xA59E0001);
}

} /* namespace game::ai::taskforce */

/* 0x514DE0: thunk to CAITaskForceGroup::Load */
void CC_STDCALL S4R_CAITaskForceGroup_Load(game::ai::taskforce::CAITaskForceGroup *self, void *stream)
{
    self->Load(stream);
}

/* 0x514ED0: thunk to CAITaskForceGroup::Save */
void CC_STDCALL S4R_CAITaskForceGroup_Save(game::ai::taskforce::CAITaskForceGroup *self, void *stream)
{
    self->Save(stream);
}
