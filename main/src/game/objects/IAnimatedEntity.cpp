/**
 * @file IAnimatedEntity.cpp
 * @brief IAnimatedEntity (IAnimatedEntity.hpp): the scalar deleting destructor of the animated entity's interface part (0x40D8F0).
 */
#include "s4.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/EntityConstants.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "msvc6_stream.h"

namespace game::simulation {

/* 0x40D8F0 (thiscall, one stack argument: the flags; ret 4): ScalarDeleting. The destructor body (DestructBody, 0x40D8B0) runs on
   this; the block is freed with bit 0 of the flags. */
IAnimatedEntity *IAnimatedEntity::ScalarDeleting(uint32_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        game_delete(this);
    return this;
}

/* 0x40D8B0 (thiscall, no arguments; ret 0): see the header. The vptr is stored first; the element loop runs from the begin to the
   end (the end is read first, as the original does); the array is freed from its begin. */
void IAnimatedEntity::DestructBody()
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<const void **>(self) = reinterpret_cast<const void *>(0x005C2530u);
    uint8_t *const end = *reinterpret_cast<uint8_t **>(self + 0x3C);
    for (uint8_t *element = *reinterpret_cast<uint8_t **>(self + 0x38); element != end; element += 0x18)
        ::new (static_cast<void *>(element)) game::tasks::CEntityEvent;
    game_delete(*reinterpret_cast<void **>(self + 0x38));
    *reinterpret_cast<void **>(self + 0x38) = nullptr;
    *reinterpret_cast<void **>(self + 0x3C) = nullptr;
    *reinterpret_cast<void **>(self + 0x40) = nullptr;
    /* ObjectBase::Destruct (0x472570, thiscall, ret 0): the object base's destructor body, not rebuilt */
    S4R_ObjectBase_Destruct(reinterpret_cast<game::simulation::ObjectBase *>(this)); /* 0x472570 */
}

/* 0x4709C0 (thiscall, one stack argument: the stream; ret 4): the base load. ObjectBase::Load (0x472610) runs first; then the vptr
   0x5C2530 is stored and the record array (+0x34: the allocator byte, then three null pointers) is reset. Then the stream gives the
   version (must be 1, else the invalid map exception is thrown), the short low bytes at +0x24 and +0x25, the words at +0x26, +0x28
   and +0x2A, the dword at +0x2C, the int at +0x30, and a count; each of the count entries is read by the persistence reader
   (0x4088D0) and cast by __RTDynamicCast (0x5B03B0, from 0x626890 to 0x626B30, the isReference flag 1) and inserted at the end of
   the record array (0x471430, thiscall on the array: position, count 1, the value; the element is copied from the cast's object).
   The allocator byte is not the caller's: the original takes its low byte from the stack argument (the stream pointer), so this
   port takes the same byte from the stream argument. The original's unwind frame (fs:[0]) is not reproduced. */
void IAnimatedEntity::LoadBase(void *stream)
{
    reinterpret_cast<game::simulation::ObjectBase *>(this)->Load(stream);

    InterfaceTail &tail = *reinterpret_cast<InterfaceTail *>(reinterpret_cast<uint8_t *>(this) + sizeof(ObjectBase));
    *reinterpret_cast<void **>(this) = ANIMATED_ENTITY_VTBL;
    tail.recordsAllocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(stream));
    tail.recordsBegin = nullptr;
    tail.recordsEnd = nullptr;
    tail.recordsCapacity = nullptr;

    msvc6::IStream &in = *static_cast<msvc6::IStream *>(stream);
    uint32_t version = 0;
    in >> &version;
    if (version != 1u) {
        /* the exception object (its vtable only) and its throw info, as the original builds them */
        struct {
            void *vtbl;
        } exception = {INVALID_MAP_EXCEPTION_VTBL};
        CXX_THROW_CALL(&exception, engine::bbsupport::CBBException::ThrowInfo());
    }

    int16_t shortValue = 0;
    in >> &shortValue;
    tail.frame = static_cast<uint8_t>(shortValue);
    in >> &shortValue;
    tail.field25 = static_cast<uint8_t>(shortValue);
    in >> &tail.gfxJob;
    in >> &tail.previousListId;
    in >> &tail.nextListId;
    in >> &tail.lastTick;
    in >> &tail.logicUpdateSlot;

    uint32_t count = 0;
    in >> &count;
    for (uint32_t index = 0; index < count; ++index) {
        void *const object = S4R_PersistenceRegistry_ReadObject(&in);
        /* the original casts with __RTDynamicCast to CEntityEvent (a failure throws); the rebuilt class has no runtime type data,
           so the class id (virtual slot 0 of every persistent object) is compared */
        auto *const record = static_cast<game::tasks::CEntityEvent *>(object);
        if (record != nullptr && record->ReturnGlobal62C724() != reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::entityEvent))
            game::persistence::ThrowInvalidEntityVersion();
        /* std::vector insert (thiscall on the record array, position, count 1, the value; ret 0xC) at the end */
        game::tasks::CEntityEvent::InsertN(
            *reinterpret_cast<msvc6::Vector<game::tasks::CEntityEvent> *>(&tail.recordsAllocator),
            reinterpret_cast<game::tasks::CEntityEvent *>(tail.recordsEnd), 1u,
            record);
    }
}

} /* namespace game::simulation */

void CC_THISCALL S4R_IAnimatedEntity_LoadBase(game::simulation::IAnimatedEntity *self, void *stream)
{
    self->LoadBase(stream);
    S4R_NO_TAIL_JUMP();
}

game::simulation::IAnimatedEntity *CC_THISCALL S4R_IAnimatedEntity_ScalarDeleting(game::simulation::IAnimatedEntity *self, uint32_t flags)
{
    game::simulation::IAnimatedEntity *result = self->ScalarDeleting(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_IAnimatedEntity_DestructBody(game::simulation::IAnimatedEntity *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}
