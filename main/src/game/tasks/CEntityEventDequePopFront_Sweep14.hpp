/* CEntityEventDequePopFront_Sweep14.hpp - the hook entry of 0x471FA0, pop_front of a deque of CEntityEvent with the front
 * element copied to an out record. Global scope, as the other deque thunks of CEntityEvent.hpp. */
#ifndef S4R_CENTITYEVENTDEQUEPOPFRONT_SWEEP14_HPP
#define S4R_CENTITYEVENTDEQUEPOPFRONT_SWEEP14_HPP

#include "msvc6.h"

namespace msvc6 { template <class T> struct DequeRecord; }
namespace game::tasks { struct CEntityEvent; }

/* 0x471FA0 (thiscall, one stack argument: the out record; ret 4; returns out) */
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEventDequeRecord_PopFrontCopy(msvc6::DequeRecord<game::tasks::CEntityEvent> *self,
                                                         game::tasks::CEntityEvent *out);

#endif
