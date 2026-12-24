/*
 * EventEngineHooks.cpp - installs the rebuilt functions of EventEngine.dll (engine::eventengine). kHooks is the table: each entry
 * is {original entry, its first 5 bytes, the replacement, the S4REBUILD_SKIP tag}. The table comes from the listing of
 * EventEngine.dll; every entry was checked against the disassembly (ret N, stores, order, return values, IAT slots).
 */
#include "msvc6.h"
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/eventengine/CEvn_Event.hpp"
#include "engine/eventengine/CEvn_Logic.hpp"
#include "engine/eventengine/CEvn_Window.hpp"
#include "engine/eventengine/EvnHandleList.hpp"
#include "engine/eventengine/IEventEngine.hpp"
#include "engine/eventengine/EventEngineHooks.hpp"

/* ---- the thunks: each keeps the calling convention and the ret N of its original entry ---- */
namespace {

using engine::eventengine::CEvn_Event;
using engine::eventengine::CEvn_Logic;
using engine::eventengine::CEvn_Window;
using engine::eventengine::EvnHandleList;
using engine::eventengine::EvnNode;
using engine::eventengine::IEventEngine;

/* 0x184011E4: ??0IEventEngine@@QAE@XZ (thiscall, ret 0) */
void CC_THISCALL EventEngineHook_IEventEngine_Construct(IEventEngine *self) { self->InitFields(); }
/* 0x1840120C: ??1IEventEngine@@UAE@XZ (thiscall, ret 0) */
void CC_THISCALL EventEngineHook_IEventEngine_Destruct(IEventEngine *self) { self->Destruct(); }
/* 0x1840184C: copy constructor (thiscall, ret 4) */
void CC_THISCALL EventEngineHook_IEventEngine_CopyFrom(IEventEngine *self, const IEventEngine *src) { self->CopyFrom(src); }
/* 0x18401897: operator= (thiscall, ret 4) */
IEventEngine *CC_THISCALL EventEngineHook_IEventEngine_Assign(IEventEngine *self, const IEventEngine *src) { return self->Assign(src); }
/* 0x1840125D: GetEventFunction (stdcall, ret 4) */
void *CC_STDCALL EventEngineHook_IEventEngine_GetEventFunction(IEventEngine *self) { return self->GetEventFunction(); }
/* 0x18401265: SendAMessage (stdcall, ret 8) */
bool CC_STDCALL EventEngineHook_IEventEngine_SendAMessage(IEventEngine *self, CEvn_Event *ev) { return self->SendAMessage(*ev); }
/* 0x18401275: SendRawLogicEvent (stdcall, ret 0x1C) */
bool CC_STDCALL EventEngineHook_IEventEngine_SendRawLogicEvent(IEventEngine *self, unsigned type, unsigned wParam, unsigned lParam,
                                                             uint8_t player, unsigned logic18, uint16_t logic1c)
{
    return self->SendRawLogicEvent(type, wParam, lParam, player, logic18, logic1c);
}
/* 0x18401300: SendRawWindowEvent (stdcall, ret 0x14) */
bool CC_STDCALL EventEngineHook_IEventEngine_SendRawWindowEvent(IEventEngine *self, void *hwnd, unsigned type, unsigned wParam, unsigned lParam)
{
    return self->SendRawWindowEvent(hwnd, type, wParam, lParam);
}
/* 0x18401380: SendRawEvent (stdcall, ret 0x10) */
bool CC_STDCALL EventEngineHook_IEventEngine_SendRawEvent(IEventEngine *self, unsigned type, unsigned wParam, unsigned lParam)
{
    return self->SendRawEvent(type, wParam, lParam);
}
/* 0x1840142C: OnEvent (stdcall, ret 8) */
bool CC_STDCALL EventEngineHook_IEventEngine_OnEvent(IEventEngine *self, CEvn_Event *ev) { return self->OnEvent(*ev); }
/* 0x18401559: UnRegisterHandle (stdcall, ret 8) */
bool CC_STDCALL EventEngineHook_IEventEngine_UnRegisterHandle(IEventEngine *self, void *handle) { return self->UnRegisterHandle(handle); }
/* 0x1840159E: DispatchSystemMessages (stdcall, ret 4) */
bool CC_STDCALL EventEngineHook_IEventEngine_DispatchSystemMessages(IEventEngine *self) { return self->DispatchSystemMessages(); }
/* 0x18401600: SetOSParam (stdcall, ret 8) */
void CC_STDCALL EventEngineHook_IEventEngine_SetOSParam(IEventEngine *self, unsigned value) { self->SetOSParam(value); }
/* 0x1840160E: SetGuiEventProc (stdcall, ret 8) */
void CC_STDCALL EventEngineHook_IEventEngine_SetGuiEventProc(IEventEngine *self, void *proc) { self->SetGuiEventProc(proc); }
/* 0x18401804: SetOSParam1 (stdcall, ret 8) */
void CC_STDCALL EventEngineHook_IEventEngine_SetOSParam1(IEventEngine *self, unsigned value) { self->SetOSParam1(value); }
/* 0x18401812: LockEventEngine (stdcall, ret 8) */
void CC_STDCALL EventEngineHook_IEventEngine_LockEventEngine(IEventEngine *self, bool lock) { self->LockEventEngine(lock); }
/* 0x18401820: SetTickPointer (stdcall, ret 8) */
void CC_STDCALL EventEngineHook_IEventEngine_SetTickPointer(IEventEngine *self, unsigned *tick) { self->SetTickPointer(tick); }
/* 0x1840182E: GetCurrentTickCounter (stdcall, ret 4) */
unsigned CC_STDCALL EventEngineHook_IEventEngine_GetCurrentTickCounter(IEventEngine *self) { return self->GetCurrentTickCounter(); }
/* 0x18401842: IsEventEngineLocked (stdcall, ret 4) */
bool CC_STDCALL EventEngineHook_IEventEngine_IsEventEngineLocked(IEventEngine *self) { return self->IsEventEngineLocked(); }

/* 0x1840176F: CEvn_Event::CEvn_Event() (thiscall, ret 0) */
void CC_THISCALL EventEngineHook_CEvn_Event_ConstructDefault(CEvn_Event *self) { self->ConstructDefault(); }
/* 0x18401943: CEvn_Event::CEvn_Event(IIIE) (thiscall, ret 0x10) */
void CC_THISCALL EventEngineHook_CEvn_Event_Construct(CEvn_Event *self, unsigned type, unsigned wParam, unsigned lParam, uint8_t flag)
{
    self->Construct(type, wParam, lParam, flag);
}
/* 0x184016F5: CEvn_Event::CEvn_Event(const&) (thiscall, ret 4) */
void CC_THISCALL EventEngineHook_CEvn_Event_CopyFrom(CEvn_Event *self, const CEvn_Event *src) { self->CopyFrom(src); }
/* 0x18401738: CEvn_Event::operator= (thiscall, ret 4) */
CEvn_Event *CC_THISCALL EventEngineHook_CEvn_Event_Assign(CEvn_Event *self, const CEvn_Event *src) { return self->Assign(src); }
/* 0x184016EE: CEvn_Event::~CEvn_Event (thiscall, ret 0) */
void CC_THISCALL EventEngineHook_CEvn_Event_Destruct(CEvn_Event *self) { self->Destruct(); }
/* 0x18401421: the atexit stub of the static CEvn_Event (cdecl, no arguments) */
void CC_CDECL EventEngineHook_SendEventStatic_Destruct() { CEvn_Event::DestructSendStatic(); }

/* 0x18401986: CEvn_Window::CEvn_Window(HWND,IIJ) (thiscall, ret 0x10) */
void CC_THISCALL EventEngineHook_CEvn_Window_Construct(CEvn_Window *self, void *hwnd, unsigned type, unsigned wParam, unsigned lParam)
{
    self->Construct(hwnd, type, wParam, lParam);
}
/* 0x184019D3: CEvn_Window::CEvn_Window(IIJ) (thiscall, ret 0xC) */
void CC_THISCALL EventEngineHook_CEvn_Window_ConstructNoHwnd(CEvn_Window *self, unsigned type, unsigned wParam, unsigned lParam)
{
    self->Construct(type, wParam, lParam);
}
/* 0x18401A38: CEvn_Window::~CEvn_Window (thiscall, ret 0) */
void CC_THISCALL EventEngineHook_CEvn_Window_Destruct(CEvn_Window *self) { self->Destruct(); }
/* 0x18401376: the atexit stub of the static CEvn_Window (cdecl, no arguments) */
void CC_CDECL EventEngineHook_SendWindowStatic_Destruct() { CEvn_Window::DestructSendStatic(); }

/* 0x18401A3F: CEvn_Logic::CEvn_Logic(const&) (thiscall, ret 4) */
void CC_THISCALL EventEngineHook_CEvn_Logic_CopyFrom(CEvn_Logic *self, const CEvn_Logic *src) { self->CopyFrom(src); }
/* 0x18401AA2: CEvn_Logic::operator= (thiscall, ret 4) */
CEvn_Logic *CC_THISCALL EventEngineHook_CEvn_Logic_Assign(CEvn_Logic *self, const CEvn_Logic *src) { return self->Assign(src); }
/* 0x18401AD1: CEvn_Logic::~CEvn_Logic (thiscall, ret 0) */
void CC_THISCALL EventEngineHook_CEvn_Logic_Destruct(CEvn_Logic *self) { self->Destruct(); }
/* 0x18401B3F: CEvn_Logic::CEvn_Logic() (thiscall, ret 0) */
void CC_THISCALL EventEngineHook_CEvn_Logic_ConstructDefault(CEvn_Logic *self) { self->ConstructDefault(); }
/* 0x18401B81: CEvn_Logic::CEvn_Logic(IIIEIG) (thiscall, ret 0x18) */
void CC_THISCALL EventEngineHook_CEvn_Logic_Construct(CEvn_Logic *self, unsigned type, unsigned wParam, unsigned lParam, uint8_t player,
                                                     unsigned logic18, uint16_t logic1c)
{
    self->Construct(type, wParam, lParam, player, logic18, logic1c);
}
/* 0x18401D70: Save (stdcall, ret 8) */
void CC_STDCALL EventEngineHook_CEvn_Logic_Save(CEvn_Logic *self, void *chunk) { self->Save(chunk); }
/* 0x18401DD1: Load (stdcall, ret 8) */
void CC_STDCALL EventEngineHook_CEvn_Logic_Load(CEvn_Logic *self, void *chunk) { self->Load(chunk); }
/* 0x184012F6: the atexit stub of the static CEvn_Logic (cdecl, no arguments) */
void CC_CDECL EventEngineHook_SendLogicStatic_Destruct() { CEvn_Logic::DestructSendStatic(); }

/* 0x18401BDC: operator new for a node (stdcall, ret 8) */
EvnNode *CC_STDCALL EventEngineHook_EvnHandleList_NewNode(EvnNode *next, EvnNode *prev) { return EvnHandleList::NewNode(next, prev); }
/* 0x18401C00: EvnHandleList::EvnHandleList (thiscall, plain ret; returns this) */
EvnHandleList *CC_THISCALL EventEngineHook_EvnHandleList_Construct(EvnHandleList *self) { return self->Construct(); }
/* 0x18401F18: frees a node (cdecl, ret 0) */
void CC_CDECL EventEngineHook_EvnHandleList_FreeNode(EvnNode *node) { EvnHandleList::FreeNode(node); }
/* 0x18401674: Insert (thiscall, ret 0xC). ECX is the ring at +4 of the list (see EvnHandleList::FromRing). */
EvnNode **CC_THISCALL EventEngineHook_EvnHandleList_Insert(void *ring, EvnNode **out, EvnNode *position, void *const *value)
{
    return EvnHandleList::FromRing(ring)->Insert(out, position, value);
}
/* 0x184016AC: Erase (thiscall, ret 4). ECX is the ring at +4 of the list (see EvnHandleList::FromRing). */
void CC_THISCALL EventEngineHook_EvnHandleList_Erase(void *ring, void *const *value)
{
    EvnHandleList::FromRing(ring)->Erase(value);
}

/* 0x18401F94: RegisterAtExit (cdecl, ret 0): 0 when registered, -1 otherwise */
int CC_CDECL EventEngineHook_RegisterAtExit(void (*fn)()) { return IEventEngine::RegisterAtExit(fn); }
/* 0x18401F68: RegisterExitCore (cdecl, ret 0) */
void *CC_CDECL EventEngineHook_RegisterExitCore(void (*fn)()) { return IEventEngine::RegisterExit(fn); }

} /* namespace */

namespace engine {
namespace eventengine {

/* the hook table; kHooks[] is constant data (no dynamic initialiser) */
const engine::DllHook kHooks[] = {
    {0x184011E4, {0x8B, 0xC1, 0x33, 0xC9, 0x89}, (void *)EventEngineHook_IEventEngine_Construct, "EventEngine::IEventEngine::Construct"},
    {0x1840120C, {0x55, 0x8B, 0xEC, 0x51, 0x56}, (void *)EventEngineHook_IEventEngine_Destruct, "EventEngine::IEventEngine::Destruct"},
    {0x1840125D, {0xB8, 0x0A, 0x10, 0x40, 0x18}, (void *)EventEngineHook_IEventEngine_GetEventFunction, "EventEngine::IEventEngine::GetEventFunction"},
    {0x18401265, {0xFF, 0x74, 0x24, 0x08, 0xFF}, (void *)EventEngineHook_IEventEngine_SendAMessage, "EventEngine::IEventEngine::SendAMessage"},
    {0x18401275, {0x55, 0x8B, 0xEC, 0xF6, 0x05}, (void *)EventEngineHook_IEventEngine_SendRawLogicEvent, "EventEngine::IEventEngine::SendRawLogicEvent"},
    {0x18401300, {0x55, 0x8B, 0xEC, 0x53, 0x33}, (void *)EventEngineHook_IEventEngine_SendRawWindowEvent, "EventEngine::IEventEngine::SendRawWindowEvent"},
    {0x18401380, {0x53, 0x33, 0xDB, 0xF6, 0x05}, (void *)EventEngineHook_IEventEngine_SendRawEvent, "EventEngine::IEventEngine::SendRawEvent"},
    {0x1840142C, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)EventEngineHook_IEventEngine_OnEvent, "EventEngine::IEventEngine::OnEvent"},
    {0x18401559, {0x55, 0x8B, 0xEC, 0x83, 0x7D}, (void *)EventEngineHook_IEventEngine_UnRegisterHandle, "EventEngine::IEventEngine::UnRegisterHandle"},
    {0x1840159E, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)EventEngineHook_IEventEngine_DispatchSystemMessages, "EventEngine::IEventEngine::DispatchSystemMessages"},
    {0x18401600, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)EventEngineHook_IEventEngine_SetOSParam, "EventEngine::IEventEngine::SetOSParam"},
    {0x1840160E, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)EventEngineHook_IEventEngine_SetGuiEventProc, "EventEngine::IEventEngine::SetGuiEventProc"},
    {0x18401804, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)EventEngineHook_IEventEngine_SetOSParam1, "EventEngine::IEventEngine::SetOSParam1"},
    {0x18401812, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)EventEngineHook_IEventEngine_LockEventEngine, "EventEngine::IEventEngine::LockEventEngine"},
    {0x18401820, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)EventEngineHook_IEventEngine_SetTickPointer, "EventEngine::IEventEngine::SetTickPointer"},
    {0x1840182E, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)EventEngineHook_IEventEngine_GetCurrentTickCounter, "EventEngine::IEventEngine::GetCurrentTickCounter"},
    {0x18401842, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)EventEngineHook_IEventEngine_IsEventEngineLocked, "EventEngine::IEventEngine::IsEventEngineLocked"},
    {0x1840184C, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)EventEngineHook_IEventEngine_CopyFrom, "EventEngine::IEventEngine::CopyFrom"},
    {0x18401897, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)EventEngineHook_IEventEngine_Assign, "EventEngine::IEventEngine::Assign"},
    {0x184016EE, {0xC7, 0x01, 0xA8, 0x30, 0x40}, (void *)EventEngineHook_CEvn_Event_Destruct, "EventEngine::CEvn_Event::Destruct"},
    {0x184016F5, {0x8B, 0xC1, 0x56, 0x8B, 0x4C}, (void *)EventEngineHook_CEvn_Event_CopyFrom, "EventEngine::CEvn_Event::CopyFrom"},
    {0x18401738, {0x8B, 0xC1, 0x56, 0x8B, 0x4C}, (void *)EventEngineHook_CEvn_Event_Assign, "EventEngine::CEvn_Event::Assign"},
    {0x1840176F, {0x33, 0xD2, 0xC7, 0x01, 0xA8}, (void *)EventEngineHook_CEvn_Event_ConstructDefault, "EventEngine::CEvn_Event::ConstructDefault"},
    {0x18401943, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)EventEngineHook_CEvn_Event_Construct, "EventEngine::CEvn_Event::Construct"},
    {0x18401986, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)EventEngineHook_CEvn_Window_Construct, "EventEngine::CEvn_Window::Construct"},
    {0x184019D3, {0x8B, 0xC1, 0x33, 0xD2, 0x8B}, (void *)EventEngineHook_CEvn_Window_ConstructNoHwnd, "EventEngine::CEvn_Window::ConstructNoHwnd"},
    {0x18401A38, {0xC7, 0x01, 0xA8, 0x30, 0x40}, (void *)EventEngineHook_CEvn_Window_Destruct, "EventEngine::CEvn_Window::Destruct"},
    {0x18401A3F, {0x8B, 0xC1, 0x56, 0x8B, 0x4C}, (void *)EventEngineHook_CEvn_Logic_CopyFrom, "EventEngine::CEvn_Logic::CopyFrom"},
    {0x18401AA2, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)EventEngineHook_CEvn_Logic_Assign, "EventEngine::CEvn_Logic::Assign"},
    {0x18401AD1, {0xC7, 0x01, 0xA8, 0x30, 0x40}, (void *)EventEngineHook_CEvn_Logic_Destruct, "EventEngine::CEvn_Logic::Destruct"},
    {0x18401B3F, {0x8B, 0xC1, 0x33, 0xD2, 0xC7}, (void *)EventEngineHook_CEvn_Logic_ConstructDefault, "EventEngine::CEvn_Logic::ConstructDefault"},
    {0x18401B81, {0x55, 0x8B, 0xEC, 0x8B, 0xC1}, (void *)EventEngineHook_CEvn_Logic_Construct, "EventEngine::CEvn_Logic::Construct"},
    {0x18401D70, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)EventEngineHook_CEvn_Logic_Save, "EventEngine::CEvn_Logic::Save"},
    {0x18401DD1, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)EventEngineHook_CEvn_Logic_Load, "EventEngine::CEvn_Logic::Load"},
    {0x18401BDC, {0x6A, 0x0C, 0xE8, 0xC3, 0x03}, (void *)EventEngineHook_EvnHandleList_NewNode, "EventEngine::EvnHandleList::NewNode"},
    {0x18401C00, {0x51, 0x8A, 0x44, 0x24, 0x03}, (void *)EventEngineHook_EvnHandleList_Construct, "EventEngine::EvnHandleList::Construct"},
    {0x18401F18, {0xFF, 0x74, 0x24, 0x04, 0xE8}, (void *)EventEngineHook_EvnHandleList_FreeNode, "EventEngine::EvnHandleList::FreeNode"},
    {0x18401674, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)EventEngineHook_EvnHandleList_Insert, "EventEngine::EvnHandleList::Insert"},
    {0x184016AC, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)EventEngineHook_EvnHandleList_Erase, "EventEngine::EvnHandleList::Erase"},
    {0x184012F6, {0xB9, 0x98, 0x41, 0x40, 0x18}, (void *)EventEngineHook_SendLogicStatic_Destruct, "EventEngine::CEvn_Logic::StaticDestruct"},
    {0x18401376, {0xB9, 0xC0, 0x41, 0x40, 0x18}, (void *)EventEngineHook_SendWindowStatic_Destruct, "EventEngine::CEvn_Window::StaticDestruct"},
    {0x18401421, {0xC7, 0x05, 0x80, 0x41, 0x40}, (void *)EventEngineHook_SendEventStatic_Destruct, "EventEngine::CEvn_Event::StaticDestruct"},
    {0x18401F94, {0xFF, 0x74, 0x24, 0x04, 0xE8}, (void *)EventEngineHook_RegisterAtExit, "EventEngine::IEventEngine::RegisterAtExit"},
    {0x18401F68, {0x83, 0x3D, 0x00, 0x42, 0x40}, (void *)EventEngineHook_RegisterExitCore, "EventEngine::IEventEngine::RegisterExit"},
};

void S4R_InstallEventEngineHooks()
{
    engine::InstallDllHooks("EventEngine.dll", 0x18400000, kHooks, sizeof kHooks / sizeof kHooks[0]);
}

} /* namespace eventengine */
} /* namespace engine */
