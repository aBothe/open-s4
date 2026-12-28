/*
 * EventEngineDeletion.cpp - the memory services of EventEngine.dll's deleting destructors (engine::eventengine::EventEngineDeletion).
 */
#include "engine/eventengine/EventEngineDeletion.hpp"
#include "engine/eventengine/EvnHandleList.hpp"

namespace engine {
namespace eventengine {

/* 0x18401F18 (cdecl, ret 0): the CRT free, the same as EvnHandleList::FreeNode */
void EventEngineDeletion::Free(void *block) { EvnHandleList::FreeNode(static_cast<EvnNode *>(block)); }

/* 0x18401FE6 (stdcall, ret 0x10): the original's SEH loop, called by its address */
void EventEngineDeletion::DestroyArray(void *array, unsigned elementSize, unsigned count, void (CC_THISCALL *destructor)(void *))
{
    ((void(CC_STDCALL *)(void *, unsigned, unsigned, void(CC_THISCALL *)(void *)))0x18401FE6)(array, elementSize, count, destructor);
}

} /* namespace eventengine */
} /* namespace engine */
