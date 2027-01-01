/**
 * @file CSystemEventHandler_OnEvent.cpp
 * @brief Slot 0 of the system event handler (0x4E9F30): the switch on the event type
 * @details
 *   The byte table 0x4EA988 and the jump table 0x4EA954 pick the case; the cases are in
 *   CSystemEventHandler_CasesA.cpp, CSystemEventHandler_CasesB.cpp and CSystemEventHandler_CaseReport.cpp. The
 *   convention is not thiscall: two stack arguments (the handler, then the event), ret 8. The original's EH frame is
 *   not reproduced; its one catch (the report file) is inside the report case.
 */
#include "msvc6.h"
#include "game/CSystemEventHandler.hpp"
#include "game/CSystemEventHandler_CaseReport.hpp"
#include "game/CSystemEventHandler_CasesA.hpp"
#include "game/CSystemEventHandler_CasesB.hpp"

namespace {

/* a case of part A leaves either its own eax or the request for the default block */
uint32_t ForwardUnlessReturned(int32_t result, const uint8_t *event)
{
    if (result == game::system_event::kJumpToDefaultBlock)
        return game::system_event::CaseDefault(event);
    return static_cast<uint32_t>(result);
}

} // namespace

uint8_t CC_STDCALL game::CSystemEventHandler::HandleEvent(engine::CEvn_Event &received)
{
    const engine::CEvn_Event *event = &received;
    using namespace game::system_event;
    const uint8_t *const bytes = reinterpret_cast<const uint8_t *>(event);
    uint32_t result;
    switch (event->type) {
    case 0x00: result = CaseZero(bytes); break;
    case 0x02: result = ForwardUnlessReturned(Case02(event), bytes); break;
    case 0x03: result = Case03(bytes); break;
    case 0x04: result = Case04(bytes); break;
    case 0x0B: result = CaseReport(event) ? 1u : CaseDefault(bytes); break;
    case 0x0D: result = ForwardUnlessReturned(Case0D(event), bytes); break;
    case 0x11: result = Case11(bytes); break;
    case 0x14: result = ForwardUnlessReturned(Case14(event), bytes); break;
    case 0x16: result = Case16(bytes); break;
    case 0x19: result = Case19(bytes); break;
    case 0x6C: result = static_cast<uint32_t>(Case6C(event)); break;
    case 0x76: result = static_cast<uint32_t>(Case76(event)); break;
    default: result = CaseDefault(bytes); break;
    }
    return result;
}

uint32_t CC_STDCALL S4R_CSystemEventHandler_OnEvent(game::CSystemEventHandler *self, const engine::CEvn_Event *event)
{
    const uint32_t result = self->game::CSystemEventHandler::HandleEvent(*const_cast<engine::CEvn_Event *>(event));
    /* not a tail call: a jump at the end would hide this function's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}
