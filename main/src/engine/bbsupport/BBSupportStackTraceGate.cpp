/*
 * BBSupportStackTraceGate.cpp - bodies of the stack trace gate (engine::bbsupport::BBSupportStackTraceGate). See the header.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportStackTraceGate.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x18007B44: the gate of the stack walk and symbol functions */
inline int32_t &Gate() { return GAME_VAR(int32_t, 0x18007B44u); }
/* 0x18007B48: the process handle given to the symbol and stack walk calls */
inline void *&Process() { return GAME_VAR(void *, 0x18007B48u); }

} /* namespace */

/* 0x180022FB: xor eax, eax; cmp [0x18007B44], eax; setg al; ret */
bool BBSupportStackTraceGate::IsEnabled()
{
    return Gate() > 0;
}

/* 0x18002307: xor eax, eax; cmp [0x18007B44], eax; jle; mov eax, [0x18007B48]; ret */
void *BBSupportStackTraceGate::ProcessIfEnabled()
{
    if (Gate() <= 0) {
        return nullptr;
    }
    return Process();
}

/* ---- hook thunks ---- */

bool CC_CDECL S4R_BBSupportStackTraceGate_IsEnabled()
{
    bool result = BBSupportStackTraceGate::IsEnabled();
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_CDECL S4R_BBSupportStackTraceGate_ProcessIfEnabled()
{
    void *result = BBSupportStackTraceGate::ProcessIfEnabled();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace bbsupport */
} /* namespace engine */
