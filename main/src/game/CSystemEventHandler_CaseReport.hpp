/* game/CSystemEventHandler_CaseReport.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_GAME_CSYSTEMEVENTHANDLER_CASEREPORT_HPP
#define S4R_GAME_CSYSTEMEVENTHANDLER_CASEREPORT_HPP

#include "engine/IEventEngine.hpp"

namespace game::system_event {

/* Case 0x0B of the event switch of CSystemEventHandler slot 0 (0x4E9F30), the problem report: entered at 0x4EA0C6 through the
 * case table, runs to the case's return at 0x4EA0FB, 0x4EA0B1 or 0x4EA479 (al = 1, then ret 8 of the slot).
 * Returns true when the case handled the event (the slot returns al = 1). Returns false when the event's wParam is not 0x70:
 * the switch then runs its default block (0x4EA51C), which forwards the event to the running state's vtable slot 2. */
bool CaseReport(const engine::CEvn_Event *event);

} /* namespace game::system_event */

#endif /* S4R_GAME_CSYSTEMEVENTHANDLER_CASEREPORT_HPP */
