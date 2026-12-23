/* game/objects/IFlyingEntity.hpp - the flying entity's part of its object (the interface IFlyingEntity, RTTI vtable 0x5CB9BC; a guess
   for the layout of the fields below, named after their use). The object is the one whose kind (+0x0A) is FlyingEntity (see
   FlyingEntityOfId). Only the fields and the method used by the rebuilt code are here. */
#ifndef S4R_IFLYINGENTITY_HPP
#define S4R_IFLYINGENTITY_HPP

#include "msvc6.h"
#include "msvc6/MsvcListHead.hpp"
#include "game/objects/FlyingPassenger.hpp"
#include "game/simulation/FlyingPassengerList.hpp"
#include "game/map/Heading.hpp"

namespace msvc6 { class OStream; }

namespace game::simulation {

class IFlyingEntity {
public:
    struct DetachRecord;

    char pad00[0x08];                           /* +0x00: the vtable and the object's base part, not read here */
    uint16_t objectId;                          /* +0x08: the object's id (the word ObjectBase::id has; DetachAllObservers reads it) */
    char pad0A[0x0E];                           /* +0x0A: the object's kind (FlyingEntity) and the rest of the base part */
    int pos;                                    /* +0x18: the entity's position, x in the low word and y in the high word (the same
                                                   layout as the objects' pos) */
    char pad1C[0x09];                           /* +0x1C */
    uint8_t field25;                            /* +0x25: not named yet; DetachAllObservers copies it into the notification record */
    char pad26[0x12];                           /* +0x26 */
    /* the array of 0x18-byte records (each with the task vtable 0x5C2524, like DetachRecord); the destructor only stores the vtable
       and frees the array. Begin, end and the end of the block. */
    DetachRecord *taskRecordsBegin;             /* +0x38 */
    DetachRecord *taskRecordsEnd;               /* +0x3C */
    DetachRecord *taskRecordsCapacity;          /* +0x40 */
    uint32_t field44;                           /* +0x44: not named yet (the debug dump writes it as an unsigned) */
    uint32_t field48;                           /* +0x48: not named yet (the debug dump writes it as an unsigned) */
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
static_assert(offsetof(IFlyingEntity, field44) == 0x44, "IFlyingEntity::field44");
static_assert(offsetof(IFlyingEntity, field48) == 0x48, "IFlyingEntity::field48");
static_assert(offsetof(IFlyingEntity, objectIdList54) == 0x54, "IFlyingEntity::objectIdList54");

}

/* the hook entry for 0x470230 (thiscall: the flying entity in ecx; the settler's id is the stack argument; ret 4) */
bool CC_THISCALL S4R_IFlyingEntity_AddPassenger(game::simulation::IFlyingEntity *self, uint32_t id);

/* the hook entry for 0x470380 (thiscall: the flying entity in ecx; no stack argument; ret 0) */
void CC_THISCALL S4R_IFlyingEntity_UnloadPassengers(game::simulation::IFlyingEntity *self);

/* the hook entry for 0x46EC00 (thiscall: the flying entity in ecx; the x and y words are the two stack arguments; ret 8) */
void CC_THISCALL S4R_IFlyingEntity_SetTarget(game::simulation::IFlyingEntity *self, uint32_t x, uint32_t y);

/* the hook entry for 0x46E970 (thiscall: the flying entity in ecx; the flags are the stack argument; ret 4) */
game::simulation::IFlyingEntity *CC_THISCALL S4R_IFlyingEntity_ScalarDeleting(game::simulation::IFlyingEntity *self, uint32_t flags);

/* the hook entry for 0x46EB10 (thiscall: the flying entity in ecx; the stream is the stack argument; ret 4) */
void CC_THISCALL S4R_IFlyingEntity_Dump(game::simulation::IFlyingEntity *self, void *stream);

/* the hook entry for 0x46EC80 (thiscall: the flying entity in ecx; no stack argument; ret 0) */
void CC_THISCALL S4R_IFlyingEntity_DetachAllObservers(game::simulation::IFlyingEntity *self);
/* 0x46E990 (thiscall, no arguments; ret 0): the destructor body, see IFlyingEntity::DestructBody */
void CC_THISCALL S4R_IFlyingEntity_DestructBody(game::simulation::IFlyingEntity *self);

#endif
