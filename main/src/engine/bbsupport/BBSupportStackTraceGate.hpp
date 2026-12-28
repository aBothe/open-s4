/*
 * BBSupportStackTraceGate.hpp - engine::bbsupport::BBSupportStackTraceGate: the gate of the stack trace and symbol functions of
 * BB_Support.dll (image base 0x18000000). The gate is the dword at 0x18007B44 (set when the DbgHelp functions are loaded), the
 * process handle the dword at 0x18007B48. The class is a guess from the use of the gate by the functions that read it.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTSTACKTRACEGATE_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTSTACKTRACEGATE_HPP

#include "msvc6.h"

namespace engine {
namespace bbsupport {

class BBSupportStackTraceGate {
public:
    /* 0x180022FB (cdecl, no arguments, plain ret, al): true when the gate 0x18007B44 is above 0 (signed) */
    static bool IsEnabled();
    /* 0x18002307 (cdecl, no arguments, plain ret, eax): the process handle 0x18007B48 when the gate is above 0, else 0 */
    static void *ProcessIfEnabled();
};

/* the hook thunks: each keeps the calling convention and the ret N of its original entry */
bool CC_CDECL S4R_BBSupportStackTraceGate_IsEnabled();
void *CC_CDECL S4R_BBSupportStackTraceGate_ProcessIfEnabled();

} /* namespace bbsupport */
} /* namespace engine */

#endif
