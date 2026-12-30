/* CursorTransportPriority_Sweep14.cpp - 0x4A1A60 (cdecl, two stack arguments: the good and the change; plain ret; no result).
 * The cursor object of 0x4A1E10 gets ChangeTransportPriority (0x49CCE0, thiscall with the good and the change, ret 8). Then the
 * event 0x25C with the transport priority record (0x7944C8) as lParam goes to the event engine, when there is one. Without a cursor
 * object nothing happens at all. Sibling of 0x4A1B00, which takes its sector from the sector table instead of the cursor.
 * The SEH frame (0x5B6199) is not reproduced: its unwind action (0x5B6190) destroys the event through IAT 0x5C10A0, and only an
 * exception inside a callee reaches it. */
#include "game/info/CTransportpriorityInfo.hpp"
#include "CursorTransportPriority_Sweep14.hpp"
#include "CInputProcessor.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/EvnEventType.hpp"
#include "game/ecosector/CEcoSector.hpp"

void CC_CDECL S4R_CursorChangeTransportPriority4A1A60(uint32_t good, int32_t change)
{
    void *const cursorObject = S4R_CursorObject4A1E10();
    if (cursorObject == nullptr)
        return;
    S4R_CEcoSector_ChangeTransportPriority(static_cast<game::ecosector::CEcoSector *>(cursorObject), static_cast<game::GoodKind>(good), change); /* 0x49CCE0 */
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(engine::EvnEventType::kInfoPanelRefresh, 0, reinterpret_cast<uintptr_t>(&::game::info::CTransportpriorityInfo::Instance()));
    if (events != nullptr)
        events->SendAMessage(ev);
}
