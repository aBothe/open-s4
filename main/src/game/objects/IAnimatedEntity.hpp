/* game/objects/IAnimatedEntity.hpp - the animated entity's interface part (RTTI IAnimatedEntity, vtable 0x5C2530; the base part of
   CBuilding and CPile, see EntityConstants.hpp). Only the scalar deleting destructor (slot 2) is rebuilt here.
   Namespace game::simulation. */
#ifndef S4R_IANIMATEDENTITY_HPP
#define S4R_IANIMATEDENTITY_HPP

#include "msvc6.h"

namespace game::simulation {

class IAnimatedEntity {
public:
    /* 0x40D8F0 (thiscall, one stack argument: the flags; ret 4; virtual slot 2 of IAnimatedEntity 0x5C2530): the scalar deleting
       destructor. The destructor body 0x40D8B0 (thiscall, no arguments, ret 0; not rebuilt) runs on this; with bit 0 of the flags
       the object is freed through 0x5AFEF6. Returns this. */
    IAnimatedEntity *ScalarDeleting(uint32_t flags);

    /* 0x40D8B0 (thiscall, no arguments; ret 0): the destructor body of the interface. The vptr becomes 0x5C2530; each 0x18-byte
       element of the array from +0x38 up to +0x3C gets the vptr 0x5C2524 (the element class is not named); the array is freed with
       operator delete (0x5AFEF6); the words +0x38, +0x3C and +0x40 become 0; the object base's destructor (0x472570, ObjectBase::Destruct,
       not rebuilt) runs last. No fs:[0] frame in the listing. */
    void DestructBody();

    /* 0x4709C0 (thiscall, one stack argument: the stream; ret 4; not virtual): the base load of an entity (CBuilding, CPile and
       CDecoObject): ObjectBase::Load, then the interface part from +0x24 (see IAnimatedEntity.cpp). Throws the invalid map
       exception when the version is not 1. */
    void LoadBase(void *stream);

    /* the interface part after the object base (+0x24 up to the record array's end), as LoadBase fills it */
    struct InterfaceTail {
        /* the names are those of MovingEntity, which has the same bytes (frame, gfxJob, the list ids, logicUpdateSlot). The
           low bytes of the shorts at +0x24 and +0x25 come from the stream; lastTick is the game tick stamp of the last update
           (CDecoObject::AdvanceAnimation and CAnimal_Update store the tick there). */
        uint8_t  frame;              /* +0x24: the animation frame of gfxJob */
        uint8_t  field25;            /* +0x25: a short's low byte from the stream */
        uint16_t gfxJob;             /* +0x26: the graphics job the entity is drawn with */
        uint16_t previousListId;     /* +0x28 */
        uint16_t nextListId;         /* +0x2A */
        uint32_t lastTick;           /* +0x2C */
        int32_t  logicUpdateSlot;    /* +0x30: the update list of CMapObjectMgr it is in, -1 for none */
        uint8_t  recordsAllocator;   /* +0x34: the vector's allocator (an empty class: one byte, its value is not used) */
        char     pad35[3];           /* +0x35 */
        uint8_t *recordsBegin;       /* +0x38: the array of 0x18-byte records */
        uint8_t *recordsEnd;         /* +0x3C */
        uint8_t *recordsCapacity;    /* +0x40 */
    };
};

}

/* the hook entry for 0x40D8F0 (thiscall: the entity in ecx; the flags are the stack argument; ret 4) */
game::simulation::IAnimatedEntity *CC_THISCALL S4R_IAnimatedEntity_ScalarDeleting(game::simulation::IAnimatedEntity *self, uint32_t flags);
/* the hook entry for 0x40D8B0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_IAnimatedEntity_DestructBody(game::simulation::IAnimatedEntity *self);
/* the hook entry for 0x4709C0 (thiscall: the entity in ecx; the stream is the stack argument; ret 4) */
void CC_THISCALL S4R_IAnimatedEntity_LoadBase(game::simulation::IAnimatedEntity *self, void *stream);

#endif
