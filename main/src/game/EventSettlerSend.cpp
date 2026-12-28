/**
 * @file EventSettlerSend.cpp
 * @brief Sends the settler event 0x47 through the event engine, 0x53D5F0 (namespace game).
 * @details
 *   The listing builds a CEvn_Event (vtable 0x5C10A8 at construction) with type 0x47, wParam = argument + *0xA15884 (also
 *   stored in 0xA1587C), lParam 0 and the handled flag 0, then calls IEventEngine::SendAMessage on the engine at 0xA32A10.
 *   The exception frame only unwinds that event; the port's destructor does the same. The eax left by the unwind is not
 *   reproduced: all seven callers (0x53DFCD to 0x53E015, and the code at 0x53EBFA) set al themselves afterwards.
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "game/EventSettlerSend.hpp"

namespace game {

namespace {

/* the value base of the settler events (the global read at 0xA15884) and the last value sent (0xA1587C) */
uint32_t &SettlerValueBase()
{
    return *reinterpret_cast<uint32_t *>(EXE_ADDRESS(0x00A15884u));
}
uint32_t &LastSettlerValue()
{
    return *reinterpret_cast<uint32_t *>(EXE_ADDRESS(0x00A1587Cu));
}

}

/* 0x53D5F0 (cdecl, one argument, plain ret): see the header. */
void CC_CDECL S4R_SendSettlerEvent47(uint32_t value)
{
    const uint32_t wParam = value + SettlerValueBase();
    LastSettlerValue() = wParam;
    engine::CEvn_Event event(0x47u, wParam, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
}

}
