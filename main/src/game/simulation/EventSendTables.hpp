/*
 * EventSendTables.hpp - SendTableEvent (0x4B4D50): the table lookup and the event send of the original
 */
#ifndef S4R_EVENTSENDTABLES_HPP
#define S4R_EVENTSENDTABLES_HPP

#include "msvc6.h"

/* 0x4B4D50 (cdecl, four stack arguments; ret 0): the event sender of the logic (CLogic::Current()->effects, slot 4) gets
   seven arguments when the two table values pass their range checks. Hook entry point. */
void CC_CDECL S4R_EventSendTables_4B4D50(int a, int b, int c, int d);

#endif
