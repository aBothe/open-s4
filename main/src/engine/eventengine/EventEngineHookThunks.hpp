/*
 * EventEngineHookThunks.hpp - hook entry points of EventEngine.dll for the functions that are not in EventEngineHooks.cpp: the
 * deleting destructors of CEvn_Event, CEvn_Window, CEvn_Logic, RebuiltEventEngine and EvnHandleList, and the two ring functions of
 * EvnHandleList. Each keeps the calling convention and the ret N of its original entry (the definitions are in
 * EventEngineHookThunks.cpp). Names are guesses where the listing does not say more: "deleting destructor" is the MSVC shape
 * (flag bit 0 frees the block, bit 1 destroys an array whose count is the DWORD before the first element).
 */
#ifndef S4R_EVENTENGINE_EVENTENGINEHOOKTHUNKS_HPP
#define S4R_EVENTENGINE_EVENTENGINEHOOKTHUNKS_HPP

#include "msvc6.h"
#include "engine/eventengine/CEvn_Event.hpp"
#include "engine/eventengine/CEvn_Logic.hpp"
#include "engine/eventengine/CEvn_Window.hpp"
#include "engine/eventengine/EvnHandleList.hpp"
#include "engine/eventengine/RebuiltEventEngine.hpp"

/* 0x1840179D (thiscall, flag byte, ret 4): deleting destructor of CEvn_Event, scalar form; returns this */
void *CC_THISCALL S4R_CEvn_Event_ScalarDeletingDestructor(engine::eventengine::CEvn_Event *self, uint8_t flags);
/* 0x184017BA (thiscall, flag byte, ret 4): deleting destructor of CEvn_Event, scalar or array; returns this, or the count block for an array */
void *CC_THISCALL S4R_CEvn_Event_DeletingDestructor(engine::eventengine::CEvn_Event *self, uint8_t flags);
/* 0x18401A1C (thiscall, flag byte, ret 4): deleting destructor of CEvn_Window; returns this */
void *CC_THISCALL S4R_CEvn_Window_ScalarDeletingDestructor(engine::eventengine::CEvn_Window *self, uint8_t flags);
/* 0x18401AF4 (thiscall, flag byte, ret 4): deleting destructor of CEvn_Logic, scalar or array; returns this, or the count block for an array */
void *CC_THISCALL S4R_CEvn_Logic_DeletingDestructor(engine::eventengine::CEvn_Logic *self, uint8_t flags);
/* 0x184018F8 (thiscall, flag byte, ret 4): deleting destructor of RebuiltEventEngine, scalar or array; returns this, or the count block */
void *CC_THISCALL S4R_RebuiltEventEngine_DeletingDestructor(engine::eventengine::RebuiltEventEngine *self, uint8_t flags);
/* 0x18401C2C (thiscall, flag byte, ret 4): deleting destructor of EvnHandleList; returns this */
void *CC_THISCALL S4R_EvnHandleList_ScalarDeletingDestructor(engine::eventengine::EvnHandleList *self, uint8_t flags);
/* 0x18401CB5 (thiscall, ECX = the ring at +4 of the list, plain ret): ClearRing */
void CC_THISCALL S4R_EvnHandleList_ClearRing(void *ring);
/* 0x18401D38 (thiscall, ECX = the ring at +4 of the list, ret 0xC): EraseRange(out, first, last) */
void CC_THISCALL S4R_EvnHandleList_EraseRange(void *ring, engine::eventengine::EvnNode **out, engine::eventengine::EvnNode *first,
                                              engine::eventengine::EvnNode *last);

#endif
