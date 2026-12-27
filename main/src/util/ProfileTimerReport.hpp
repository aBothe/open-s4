/* util/ProfileTimerReport.hpp - hook thunks of the ProfileTimer functions that are ported in ProfileTimerReport.cpp.
 * Stop (0x59AF10) is the rebuilt member; ElapsedMs (0x59AF30) and Report (0x59AF90) were x87 code and are ported now. */
#ifndef S4R_UTIL_PROFILETIMERREPORT_HPP
#define S4R_UTIL_PROFILETIMERREPORT_HPP

#include "msvc6.h"
#include "util/ProfileTimer.hpp"

void CC_THISCALL S4R_ProfileTimer_Start(util::ProfileTimer *self);                                         /* 0x59AEF0 */
void CC_THISCALL S4R_ProfileTimer_Stop(util::ProfileTimer *self);                                          /* 0x59AF10 */
double CC_THISCALL S4R_ProfileTimer_ElapsedMs(util::ProfileTimer *self);                                   /* 0x59AF30 (x87: st0) */
const char *CC_THISCALL S4R_ProfileTimer_Report(util::ProfileTimer *self, uint32_t first, uint32_t second); /* 0x59AF90 */

#endif
