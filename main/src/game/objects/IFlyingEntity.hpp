/* game/objects/IFlyingEntity.hpp - the flying entity's part of its object (the interface IFlyingEntity, RTTI vtable 0x5CB9BC; a guess
   for the layout of the fields below, named after their use). The object is the one whose kind (+0x0A) is FlyingEntity (see
   FlyingEntityOfId). Only the fields and the method used by the rebuilt code are here. */
#ifndef S4R_IFLYINGENTITY_HPP
#define S4R_IFLYINGENTITY_HPP

#include "msvc6.h"
#include "msvc6_stream.h"
#include "msvc6/MsvcListHead.hpp"
#include "game/objects/FlyingPassenger.hpp"
#include "game/simulation/FlyingPassengerList.hpp"
#include "game/map/Heading.hpp"

namespace msvc6 { class OStream; }

namespace game::simulation {

class IFlyingEntity {
public:
    struct DetachRecord;

    void     *vtbl;                             /* +0x00: the vptr (0x5C2530 while the base constructor runs, then 0x5CB9BC) */
    char pad04[0x04];                           /* +0x04 */
    uint16_t objectId;                          /* +0x08: the object's id (the word ObjectBase::id has; DetachAllObservers reads it) */
    uint8_t  kind;                              /* +0x0A: the object's kind (ObjectKind::FlyingEntity, 0x40, set by the constructor) */
    char pad0B[0x14 - 0x0B];                    /* +0x0B */
    uint32_t objectFlags;                       /* +0x14: the object's flags (ObjectBase::flags; the constructor sets 0x8000) */
    int pos;                                    /* +0x18: the entity's position, x in the low word and y in the high word (the same
                                                   layout as the objects' pos) */
    char pad1C[0x08];                           /* +0x1C */
    uint8_t field24;                            /* +0x24: zeroed by the constructor (meaning not known) */
    uint8_t field25;                            /* +0x25: not named yet; DetachAllObservers copies it into the notification record */
    uint16_t word26;                            /* +0x26: zeroed by the constructor (meaning not known) */
    uint16_t word28;                            /* +0x28: zeroed by the constructor (meaning not known) */
    uint16_t word2A;                            /* +0x2A: zeroed by the constructor (meaning not known) */
    uint32_t field2C;                           /* +0x2C: zeroed by the constructor (meaning not known) */
    uint32_t field30;                           /* +0x30: -1 after the constructor (meaning not known) */
    uint8_t  taskRecordsAlloc;                  /* +0x34: the allocator byte of the task record array (the constructor's argument) */
    char pad35[0x03];                           /* +0x35 */
    /* the array of 0x18-byte records (each with the task vtable 0x5C2524, like DetachRecord); the destructor only stores the vtable
       and frees the array. Begin, end and the end of the block. */
    DetachRecord *taskRecordsBegin;             /* +0x38 */
    DetachRecord *taskRecordsEnd;               /* +0x3C */
    DetachRecord *taskRecordsCapacity;          /* +0x40 */
    uint32_t effectKind;                        /* +0x44: the kind the constructor was given; the effect sender is asked with it */
    uint32_t effectEntry;                       /* +0x48: the entry that the effect sender's CallAddEntry returns for (kind, lo, hi) */
    uint16_t targetX;                           /* +0x4C: the target's x (SetTarget) */
    uint16_t targetY;                           /* +0x4E: the target's y (SetTarget) */
    uint16_t flags;                             /* +0x50: flags word; AddPassenger clears 0x02, sets 0x04, and sets 0x08 when the
                                                   three words below are zero */
    game::map::Heading heading;                      /* +0x52: where it faces (UnloadPassengers: (heading + 3) % 6, the byte signed) */
    char pad53[0x01];                           /* +0x53 */
    msvc6::MsvcListHead objectIdList54;         /* +0x54: the object id list (WriteObjectIds, 0x47A480); its head sentinel is at +0x58 */
    FlyingPassengerList passengers;             /* +0x60: the passenger list (the allocator byte at +0x60, _First at +0x64) */
    char pad70[0x08];                           /* +0x70 */
    uint32_t field78;                           /* +0x78: tested for zero by AddPassenger (named after the test) */
    uint32_t field7C;                           /* +0x7C */
    uint32_t field80;                           /* +0x80 */

    /* 0x46E880 (thiscall, four stack arguments: id, kind, lo, hi; ret 0x10; eax = this, not read by its caller 0x46F6C0): the base
       constructor of the flying entity. The object base part is made by 0x4724C0 (not rebuilt, the id). Then the vptr 0x5C2530, the
       task record array (allocator byte = the id's low byte, three null pointers), the words of +0x24..+0x34 (-1 at +0x30), the list
       head at +0x54 (the same allocator byte, a self-linked node from operator new 0x5B0242, size 0), the vptr 0x5CB9BC, heading 0,
       flags 2, the kind (+0x44), the target (lo, hi), the flags 0x8000 and the kind byte 0x40 (FlyingEntity). The event sender's
       slot 10 with (kind, lo, hi) gives effectEntry. The EH frame of the original guards the construction only: not reproduced. */
    void ConstructBase(int32_t id, uint32_t kind, uint32_t lo, uint32_t hi);

    /* 0x46EA50 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor, the base of CManakopter. The base
       record IAnimatedEntity::LoadBase (0x4709C0) runs first; its unwind action is IAnimatedEntity::DestructBody (0x40D8B0). Then the
       object id list at +0x54 (ObjectIdList::Load, 0x47A340), whose unwind action frees the list (0x41EE10). Then the vptr 0x5CB9BC and
       the version (a dword): when it is 1, the heading (a short, low byte), the dwords +0x44 and +0x48, the words +0x4C and +0x4E and the
       short +0x50 are read. Another version returns without reading them and without an exception. */
    IFlyingEntity *ConstructForLoad(msvc6::IStream &stream);

    /* 0x470230 (thiscall, one stack argument: the settler's id; ret 4; returns bool): takes the settler on board. The id must be a
       settler (kind 1) that is not yet taken (field14 flag 0x4000000 clear). It is added to the passenger list unless it is listed
       already; then it leaves its walk (0x526040), its cell word is cleared (0x681E08), field14 gets 0x8000, and the flags word
       changes as above. Returns false when the settler is not taken. */
    bool AddPassenger(uint32_t id);

    /* 0x470380 (thiscall, no stack argument; ret 0): every passenger leaves the entity, the last one first. Each gets two tasks
       at the position one step from the entity's position (the step is chosen by heading); the list is then empty, the flags
       word becomes (flags & 0xFFF3) | 0x02, and the words +0x78, +0x7C, +0x80 become 0x3E7, 3, 0x3E7. */
    void UnloadPassengers();

    /* 0x46EC00 (thiscall, two stack arguments: x and y, the low words; ret 8): the flags word gets 1, the target words are set,
       and the object is registered for the logic update (0x470C70 with 1). */
    void SetTarget(uint32_t x, uint32_t y);
    /* 0x46E990 (thiscall, no arguments; ret 0): the destructor body. The vtable becomes IFlyingEntity's; the list at +0x54 is
       emptied (each node erased through MsvcListHead::Erase, then the head is freed); the vtable becomes 0x5C2530's; the task records
       get their vtable 0x5C2524 and the array is freed; then ObjectBase::Destruct (0x472570). The original's EH frame (handler
       0x5B43C8) is not reproduced, as in the other destructors. */
    void DestructBody();
    /* 0x46E970 (thiscall, one stack argument: the flags; ret 4; virtual slot 2 of IFlyingEntity 0x5CB9BC): the scalar deleting
       destructor. DestructBody runs; with bit 0 of the flags the object is freed through 0x5AFEF6. Returns this. */
    IFlyingEntity *ScalarDeleting(uint32_t flags);
    /* 0x46EB10 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base record (0x470B10, called by
       address), WriteObjectIds of the list at +0x54, then ' ' 1 ' ', the heading (signed byte), the unsigned words at +0x44 and
       +0x48, the unsigned shorts at +0x4C and +0x4E and the short at +0x50, each as ' ' value ' '. */
    void Dump(msvc6::OStream &os);

    /* The record that DetachAllObservers passes to the observers (0x18 bytes; the vtable is the task vtable 0x5C2524). */
    struct DetachRecord {
        void *vtbl;        /* +0x00: 0x005C2524 */
        int type;          /* +0x04: 9 */
        int sub;           /* +0x08: 0 */
        uint32_t id;       /* +0x0C: the entity's id */
        uint32_t field25;  /* +0x10: the entity's byte +0x25 */
        int tail;          /* +0x14: 0 */
    };

    /* 0x46EC80 (vtable slot 4 of IFlyingEntity 0x5CB9BC; thiscall, no arguments; ret 0): the observers of the entity are told it
       goes (0x47A240 with a DetachRecord, slot 20 of each observer), the observer list is cleared (0x47A160), the trace "FlyingEntity:
       DetachAllObservers for ID %i called!" is written (0x4F69B0), and the count of the entity's bucket goes down (0x46F540 on the
       global at 0x732BC0). The original's EH frame has no try block; its only cleanup stores the vtable into the record (0x41A220),
       so the rebuild has none. */
    void DetachAllObservers();
};

static_assert(sizeof(IFlyingEntity::DetachRecord) == 0x18, "IFlyingEntity::DetachRecord");
static_assert(offsetof(IFlyingEntity, objectId) == 0x08, "IFlyingEntity::objectId");
static_assert(offsetof(IFlyingEntity, field25) == 0x25, "IFlyingEntity::field25");
static_assert(offsetof(IFlyingEntity, targetX) == 0x4C, "IFlyingEntity::targetX");
static_assert(offsetof(IFlyingEntity, targetY) == 0x4E, "IFlyingEntity::targetY");
static_assert(offsetof(IFlyingEntity, pos) == 0x18, "IFlyingEntity::pos");
static_assert(offsetof(IFlyingEntity, flags) == 0x50, "IFlyingEntity::flags");
static_assert(offsetof(IFlyingEntity, heading) == 0x52, "IFlyingEntity::heading");
static_assert(offsetof(IFlyingEntity, passengers) == 0x60, "IFlyingEntity::passengers");
static_assert(offsetof(IFlyingEntity, field78) == 0x78, "IFlyingEntity::field78");
static_assert(offsetof(IFlyingEntity, field7C) == 0x7C, "IFlyingEntity::field7C");
static_assert(offsetof(IFlyingEntity, field80) == 0x80, "IFlyingEntity::field80");
static_assert(offsetof(IFlyingEntity, effectKind) == 0x44, "IFlyingEntity::effectKind");
static_assert(offsetof(IFlyingEntity, effectEntry) == 0x48, "IFlyingEntity::effectEntry");
static_assert(offsetof(IFlyingEntity, objectIdList54) == 0x54, "IFlyingEntity::objectIdList54");
static_assert(offsetof(IFlyingEntity, kind) == 0x0A, "IFlyingEntity::kind");
static_assert(offsetof(IFlyingEntity, objectFlags) == 0x14, "IFlyingEntity::objectFlags");
static_assert(offsetof(IFlyingEntity, field24) == 0x24, "IFlyingEntity::field24");
static_assert(offsetof(IFlyingEntity, word26) == 0x26, "IFlyingEntity::word26");
static_assert(offsetof(IFlyingEntity, field2C) == 0x2C, "IFlyingEntity::field2C");
static_assert(offsetof(IFlyingEntity, field30) == 0x30, "IFlyingEntity::field30");
static_assert(offsetof(IFlyingEntity, taskRecordsAlloc) == 0x34, "IFlyingEntity::taskRecordsAlloc");
static_assert(offsetof(IFlyingEntity, taskRecordsBegin) == 0x38, "IFlyingEntity::taskRecordsBegin");

}

/* the hook entry for 0x470230 (thiscall: the flying entity in ecx; the settler's id is the stack argument; ret 4) */
bool CC_THISCALL S4R_IFlyingEntity_AddPassenger(game::simulation::IFlyingEntity *self, uint32_t id);

/* the hook entry for 0x470380 (thiscall: the flying entity in ecx; no stack argument; ret 0) */
void CC_THISCALL S4R_IFlyingEntity_UnloadPassengers(game::simulation::IFlyingEntity *self);

/* the hook entry for 0x46EC00 (thiscall: the flying entity in ecx; the x and y words are the two stack arguments; ret 8) */
void CC_THISCALL S4R_IFlyingEntity_SetTarget(game::simulation::IFlyingEntity *self, uint32_t x, uint32_t y);

/* the hook entry for 0x46E880 (thiscall: the flying entity in ecx; four stack arguments: id, kind, lo, hi; ret 0x10) */
void CC_THISCALL S4R_IFlyingEntity_ConstructBase(game::simulation::IFlyingEntity *self, int32_t id, uint32_t kind, uint32_t lo, uint32_t hi);

/* the hook entry for 0x46E970 (thiscall: the flying entity in ecx; the flags are the stack argument; ret 4) */
game::simulation::IFlyingEntity *CC_THISCALL S4R_IFlyingEntity_ScalarDeleting(game::simulation::IFlyingEntity *self, uint32_t flags);

/* the hook entry for 0x46EB10 (thiscall: the flying entity in ecx; the stream is the stack argument; ret 4) */
void CC_THISCALL S4R_IFlyingEntity_Dump(game::simulation::IFlyingEntity *self, void *stream);

/* the hook entry for 0x46EC80 (thiscall: the flying entity in ecx; no stack argument; ret 0) */
void CC_THISCALL S4R_IFlyingEntity_DetachAllObservers(game::simulation::IFlyingEntity *self);
/* 0x46E990 (thiscall, no arguments; ret 0): the destructor body, see IFlyingEntity::DestructBody */
void CC_THISCALL S4R_IFlyingEntity_DestructBody(game::simulation::IFlyingEntity *self);
/* 0x46EA50 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor, see IFlyingEntity::ConstructForLoad */
game::simulation::IFlyingEntity *CC_THISCALL S4R_IFlyingEntity_ConstructForLoad(game::simulation::IFlyingEntity *self, void *stream);

#endif
