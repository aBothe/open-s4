/* game/objects/IAnimatedEntity.hpp - the animated entity's interface part (RTTI IAnimatedEntity, vtable 0x5C2530; the base part of
   CBuilding and CPile, see EntityConstants.hpp). Only the scalar deleting destructor (slot 2) is rebuilt here.
   Namespace game::simulation. */
#ifndef S4R_IANIMATEDENTITY_HPP
#define S4R_IANIMATEDENTITY_HPP

#include "msvc6.h"
#include "msvc6_vector.h"
#include "game/objects/ObjectBase.hpp"
#include "game/tasks/CEntityEvent.hpp"

namespace msvc6 {
class IStream;
}

namespace game::simulation {

/* Converted: the decorative objects derive from it. CBuilding, CPile and the moving entities do not yet: they use the
   functions below on their own memory and write their own vtable of the binary. Its fields are the bytes +0x24 to +0x43. */
class IAnimatedEntity : public ObjectBase {
public:
    /* slots 25 to 27 */
    virtual void TickLogic() {}                                      /* 25: the work of one tick; pure in the original */
    virtual void DiscardEvents();                                    /* 26: 0x471340, MovingEntity::ClearEvents */
    virtual void ReactToEvent(tasks::CEntityEvent *event) {}         /* 27: 0x40D740, takes the event and does nothing */

    /* slot 1 (0x470B10): the base record of an entity, MovingEntity::WriteBase */
    void WriteSaveRecord(msvc6::OStream &stream) override;
    /* slot 2 (0x40D8F0): DestructBody */
    ~IAnimatedEntity() override;
    /* slot 20 (0x471130): the event is queued, CBuilding::PostEvent */
    uint32_t ReceiveEvent(void *event) override;

    /* 0x4724C0: ObjectBase::Construct; the fields of this part are left to the derived constructor */
    explicit IAnimatedEntity(int id);
    /* 0x4709C0: LoadBase */
    explicit IAnimatedEntity(msvc6::IStream &stream);

    /* 0x40D8F0 (thiscall, one stack argument: the flags; ret 4): the scalar deleting destructor of the objects that have
       the vtable 0x5C2530 of the binary. DestructBody, then with bit 0 of the flags the block is freed. Returns this. */
    IAnimatedEntity *ScalarDeleting(uint32_t flags);

    /* 0x40D8B0 (thiscall, no arguments; ret 0): the destructor body. The vptr becomes 0x5C2530; each 0x18-byte element of
       the array from +0x38 up to +0x3C gets the vptr 0x5C2524; the array is freed with operator delete (0x5AFEF6); the
       words +0x38, +0x3C and +0x40 become 0; ObjectBase::Destruct (0x472570) runs last. */
    void DestructBody();

    /* 0x4709C0 (thiscall, one stack argument: the stream; ret 4): the base load of an entity (also CBuilding and CPile):
       ObjectBase::Load, then this part (see IAnimatedEntity.cpp). Throws the invalid map exception when the version is
       not 1. */
    void LoadBase(void *stream);

    /* the names are those of MovingEntity, which has the same bytes */
    uint8_t  animationFrame;     /* +0x24: the frame of the image of graphicsJob */
    uint8_t  byte25;             /* +0x25 */
    uint16_t graphicsJob;        /* +0x26: the graphics job the entity is drawn with */
    uint16_t word28;             /* +0x28: the previous id of the sector list */
    uint16_t word2A;             /* +0x2A: the next id of the sector list */
    uint32_t lastStepTick;       /* +0x2C: the game tick of the last step */
    int      logicUpdateSlot;    /* +0x30: the update list of CMapObjectMgr it is in, -1 for none */
    msvc6::Vector<tasks::CEntityEvent> events; /* +0x34: the events waiting for the entity */
};

static_assert(sizeof(IAnimatedEntity) == 0x44, "IAnimatedEntity size");
static_assert(offsetof(IAnimatedEntity, animationFrame) == 0x24, "animationFrame");
static_assert(offsetof(IAnimatedEntity, graphicsJob) == 0x26, "graphicsJob");
static_assert(offsetof(IAnimatedEntity, word28) == 0x28, "word28");
static_assert(offsetof(IAnimatedEntity, word2A) == 0x2A, "word2A");
static_assert(offsetof(IAnimatedEntity, lastStepTick) == 0x2C, "lastStepTick");
static_assert(offsetof(IAnimatedEntity, logicUpdateSlot) == 0x30, "logicUpdateSlot");
static_assert(offsetof(IAnimatedEntity, events) == 0x34, "events");

}

/* the hook entry for 0x40D8F0 (thiscall: the entity in ecx; the flags are the stack argument; ret 4) */
game::simulation::IAnimatedEntity *CC_THISCALL S4R_IAnimatedEntity_ScalarDeleting(game::simulation::IAnimatedEntity *self, uint32_t flags);
/* the hook entry for 0x40D8B0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_IAnimatedEntity_DestructBody(game::simulation::IAnimatedEntity *self);
/* the hook entry for 0x4709C0 (thiscall: the entity in ecx; the stream is the stack argument; ret 4) */
void CC_THISCALL S4R_IAnimatedEntity_LoadBase(game::simulation::IAnimatedEntity *self, void *stream);

#endif
