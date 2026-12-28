/*
 * EventEngineHookThunks.cpp - definitions of the hook thunks declared in EventEngineHookThunks.hpp. The deleting destructors follow
 * the listing's shape: the body (the class's Destruct), then the operator delete when flag bit 0 is set. Flag bit 1 selects the array
 * form; the element destructor is the class's Destruct, called by the CRT loop of EventEngineDeletion::DestroyArray.
 */
#include "engine/eventengine/EventEngineHookThunks.hpp"
#include "engine/eventengine/EventEngineDeletion.hpp"

using engine::eventengine::CEvn_Event;
using engine::eventengine::CEvn_Logic;
using engine::eventengine::CEvn_Window;
using engine::eventengine::EventEngineDeletion;
using engine::eventengine::EvnHandleList;
using engine::eventengine::EvnNode;
using engine::eventengine::RebuiltEventEngine;

namespace {

/* the element destructors the CRT loop calls (thiscall, the element in ECX) */
void CC_THISCALL DestructEvent(void *element) { static_cast<CEvn_Event *>(element)->Destruct(); }
void CC_THISCALL DestructLogic(void *element) { static_cast<CEvn_Logic *>(element)->Destruct(); }
void CC_THISCALL DestructRebuiltEventEngine(void *element) { static_cast<RebuiltEventEngine *>(element)->Destruct(); }

/* the array form shared by the array deleting destructors: the element count is the DWORD before the first element, and the
 * block that is freed (and returned) starts there */
void *DeleteArray(void *firstElement, unsigned elementSize, void (CC_THISCALL *destructor)(void *), uint8_t flags)
{
    uint8_t *countBlock = static_cast<uint8_t *>(firstElement) - 4;
    unsigned count = *reinterpret_cast<unsigned *>(countBlock);
    EventEngineDeletion::DestroyArray(firstElement, elementSize, count, destructor);
    if (flags & 1)
        EventEngineDeletion::Free(countBlock);
    return countBlock;
}

} /* namespace */

/* 0x1840179D (thiscall, ret 4): scalar form, the body is CEvn_Event::Destruct (vtable 0x184030A8) */
void *CC_THISCALL S4R_CEvn_Event_ScalarDeletingDestructor(CEvn_Event *self, uint8_t flags)
{
    self->Destruct();
    if (flags & 1)
        EventEngineDeletion::Free(self);
    return self;
}

/* 0x184017BA (thiscall, ret 4): element size 0x18 (sizeof CEvn_Event) */
void *CC_THISCALL S4R_CEvn_Event_DeletingDestructor(CEvn_Event *self, uint8_t flags)
{
    if (flags & 2)
        return DeleteArray(self, 0x18, &DestructEvent, flags);
    self->Destruct();
    if (flags & 1)
        EventEngineDeletion::Free(self);
    return self;
}

/* 0x18401A1C (thiscall, ret 4): the body is CEvn_Window::Destruct (0x18401A38) */
void *CC_THISCALL S4R_CEvn_Window_ScalarDeletingDestructor(CEvn_Window *self, uint8_t flags)
{
    self->Destruct();
    if (flags & 1)
        EventEngineDeletion::Free(self);
    return self;
}

/* 0x18401AF4 (thiscall, ret 4): element size 0x20 (sizeof CEvn_Logic) */
void *CC_THISCALL S4R_CEvn_Logic_DeletingDestructor(CEvn_Logic *self, uint8_t flags)
{
    if (flags & 2)
        return DeleteArray(self, 0x20, &DestructLogic, flags);
    self->Destruct();
    if (flags & 1)
        EventEngineDeletion::Free(self);
    return self;
}

/* 0x184018F8 (thiscall, ret 4): element size 0x28 (sizeof RebuiltEventEngine) */
void *CC_THISCALL S4R_RebuiltEventEngine_DeletingDestructor(RebuiltEventEngine *self, uint8_t flags)
{
    if (flags & 2)
        return DeleteArray(self, 0x28, &DestructRebuiltEventEngine, flags);
    self->Destruct();
    if (flags & 1)
        EventEngineDeletion::Free(self);
    return self;
}

/* 0x18401C2C (thiscall, ret 4): the body is EvnHandleList::Destruct (0x18401C48) */
void *CC_THISCALL S4R_EvnHandleList_ScalarDeletingDestructor(EvnHandleList *self, uint8_t flags)
{
    self->Destruct();
    if (flags & 1)
        EventEngineDeletion::Free(self);
    return self;
}

/* 0x18401CB5: the original takes the ring (this + 4) in ECX; the member works on the list object */
void CC_THISCALL S4R_EvnHandleList_ClearRing(void *ring) { EvnHandleList::FromRing(ring)->ClearRing(); }

/* 0x18401D38: ECX is the ring (this + 4); the three stack arguments are out, first, last (ret 0xC) */
void CC_THISCALL S4R_EvnHandleList_EraseRange(void *ring, EvnNode **out, EvnNode *first, EvnNode *last)
{
    EvnHandleList::FromRing(ring)->EraseRange(out, first, last);
}
