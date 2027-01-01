/* game/objects/IFlyingEntity.hpp - the flying entity's part of its object (the interface IFlyingEntity, RTTI, the exe's vtable
   0x5CB9BC), a C++ class between IAnimatedEntity and CManakopter (a guess for the layout of the fields below, named after their
   use). The object is the one whose kind (+0x0A) is FlyingEntity (see FlyingEntityOfId). */
#pragma once

#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "msvc6/MsvcListHead.hpp"
#include "game/objects/FlyingPassenger.hpp"
#include "game/simulation/FlyingPassengerList.hpp"
#include "game/map/Heading.hpp"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/objects/ObjectIdList.hpp"

namespace io::stream { class TextReader; class TextWriter; }

namespace game::simulation {

class IFlyingEntity : public IAnimatedEntity {
public:
    /* the kinds of the object table that are of this class (CObjectList::Get) */
    static constexpr bool AcceptsKind(ObjectKind kind) { return kind == ObjectKind::FlyingEntity; }

    /* the virtual slots, in the order of the exe's vtable 0x5CB9BC; the others are the base's */
    void WriteSaveRecord(io::stream::TextWriter &stream) override { Dump(stream); }  /* 1: 0x46EB10 */
    void ClearSelectionMarks() override { ObjectBase::ClearSelectionMarks(); } /* 3 */
    void EntitySlot4() override { DetachAllObservers(); }                    /* 4: 0x46EC80 */
    void EntitySlot16(int value) override;                                   /* 16: 0x46EC40 */
    virtual void AddToWalkerList(uint32_t id);                               /* 28: 0x46EC20 */
    virtual void NotifyWalkers(uint32_t value);                              /* 29: 0x46EC60 */
    virtual void Slot30(uint32_t value) {}                                   /* 30: 0x46E960, the value is ignored */

    /* IAnimatedEntity holds +0x24 to +0x43 (the events are the task records) */
    uint32_t effectKind;                        /* +0x44: the kind the constructor was given; the effect sender is asked with it */
    uint32_t effectEntry;                       /* +0x48: the entry that the effect sender's CallAddEntry returns for (kind, lo, hi) */
    uint16_t targetX;                           /* +0x4C: the target's x (SetTarget) */
    uint16_t targetY;                           /* +0x4E: the target's y (SetTarget) */
    uint16_t flags;                             /* +0x50: the flying flags word (hides ObjectBase::flags, the object flags);
                                                   AddPassenger clears 0x02, sets 0x04, and sets 0x08 when the three words
                                                   below are zero */
    game::map::Heading heading;                 /* +0x52: where it faces (UnloadPassengers: (heading + 3) % 6, the byte signed) */
    char pad53[0x01];                           /* +0x53 */
    msvc6::MsvcListHead objectIdList54;         /* +0x54: the walker list, an ObjectIdList (Walkers); its sentinel is at +0x58 */
    FlyingPassengerList passengers;             /* +0x60: the passenger list (the allocator byte at +0x60, _First at +0x64) */
    uint32_t eventValue70;                      /* +0x70: an effect entry of the manakopter (CManakopter) */
    uint32_t eventValue74;                      /* +0x74: the other one */
    uint32_t field78;                           /* +0x78: tested for zero by AddPassenger (named after the test) */
    uint32_t field7C;                           /* +0x7C */
    uint32_t field80;                           /* +0x80 */

    /* the list at +0x54 as the object id list */
    ObjectIdList &Walkers() { return *reinterpret_cast<ObjectIdList *>(&objectIdList54); }

    /* the block came from operator new (0x5B0242) */
    static void operator delete(void *block) { msvc6::OperatorDelete(block); }

    /* 0x46E880 (thiscall, four stack arguments: id, kind, lo, hi; ret 0x10): the creation constructor. ObjectBase::Construct(id),
       the events (allocator byte = the id's low byte), the words of +0x24..+0x34 (-1 at +0x30), the list head at +0x54 (the same
       allocator byte, a self-linked node, size 0), heading 0, flags 2, the kind (+0x44), the target (lo, hi), the object flag
       0x8000 and the kind byte 0x40 (FlyingEntity). The event sender's slot 10 with (kind, lo, hi) gives effectEntry. */
    IFlyingEntity(int32_t id, uint32_t kind, uint32_t lo, uint32_t hi);

    /* 0x46EA50 (thiscall, one stack argument: the stream; ret 4): the load constructor, the base of CManakopter. The base load
       (IAnimatedEntity, 0x4709C0), the object id list at +0x54 (ObjectIdList::Load, 0x47A340), then the version (a dword): when
       it is 1, the heading (a short, low byte), the dwords +0x44 and +0x48, the words +0x4C and +0x4E and the short +0x50.
       Another version returns without reading them and without an exception. */
    explicit IFlyingEntity(io::stream::TextReader &stream);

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
    /* 0x46E990 (the destructor body; slot 2 is 0x46E970): the list at +0x54 is emptied (each node erased, then the head is
       freed); ~IAnimatedEntity then clears the events and runs ObjectBase::Destruct. */
    ~IFlyingEntity() override;

    /* 0x46EB10 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base record (0x470B10, called by
       address), WriteObjectIds of the list at +0x54, then ' ' 1 ' ', the heading (signed byte), the unsigned words at +0x44 and
       +0x48, the unsigned shorts at +0x4C and +0x4E and the short at +0x50, each as ' ' value ' '. */
    void Dump(io::stream::TextWriter &os);

    /* 0x46EC80 (vtable slot 4 of IFlyingEntity 0x5CB9BC; thiscall, no arguments; ret 0): the observers of the entity are told it
       goes (0x47A240 with a CEntityEvent, slot 20 of each observer), the observer list is cleared (0x47A160), the trace "FlyingEntity:
       DetachAllObservers for ID %i called!" is written (0x4F69B0), and the count of the entity's bucket goes down (0x46F540 on the
       global at 0x732BC0). The original's EH frame has no try block; its only cleanup stores the vtable into the record (0x41A220),
       so the rebuild has none. */
    void DetachAllObservers();
};

static_assert(sizeof(IFlyingEntity) == 0x84, "IFlyingEntity size");
static_assert(offsetof(IFlyingEntity, effectKind) == 0x44, "IFlyingEntity::effectKind");
static_assert(offsetof(IFlyingEntity, effectEntry) == 0x48, "IFlyingEntity::effectEntry");
static_assert(offsetof(IFlyingEntity, targetX) == 0x4C, "IFlyingEntity::targetX");
static_assert(offsetof(IFlyingEntity, targetY) == 0x4E, "IFlyingEntity::targetY");
static_assert(offsetof(IFlyingEntity, flags) == 0x50, "IFlyingEntity::flags");
static_assert(offsetof(IFlyingEntity, heading) == 0x52, "IFlyingEntity::heading");
static_assert(offsetof(IFlyingEntity, objectIdList54) == 0x54, "IFlyingEntity::objectIdList54");
static_assert(offsetof(IFlyingEntity, passengers) == 0x60, "IFlyingEntity::passengers");
static_assert(offsetof(IFlyingEntity, eventValue70) == 0x70, "IFlyingEntity::eventValue70");
static_assert(offsetof(IFlyingEntity, field78) == 0x78, "IFlyingEntity::field78");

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
