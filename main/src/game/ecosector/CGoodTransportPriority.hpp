/* game/CGoodTransportPriority.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGOODTRANSPORTPRIORITY_HPP
#define S4R_CGOODTRANSPORTPRIORITY_HPP

#include "msvc6.h"
#include "game/TribeKind.hpp"

/* CGoodTransportPriority.cpp

   CGoodTransportPriority (RTTI name, vtable 0x5D7298; the vtable has the two slots 0x4A5900 and 0x4A5700 (Save)).
   The sub-object at +0x240 of CEcoSector, built by CEcoSector's constructor through 0x4A5A60 with a tribe
   (TribeKind: the low byte of the argument; DarkTribe and values above 4 have no table). Layout (checked by the offsets below):
   a table of 43 unsigned shorts from +4 whose values are copied from the globals 0x7939xx..0x793Fxx by the
   selector, the count +0x5C (0x1C..0x1E, from the selector), and a flag +0x60 set by the constructor. The
   meaning of the table and of the count is not known yet; the names come from their use. The size is at least
   0x61 (the enclosing class decides the rest). */
namespace game::ecosector {

class CGoodTransportPriority {
public:
    CGoodTransportPriority *Construct(game::simulation::TribeKind tribe); /* 0x4A5A60 */
    void FillRomans();                 /* 0x4A5AE0 */
    void FillMayans();                 /* 0x4A5C20 */
    void FillVikings();                /* 0x4A5D70 */
    void FillTrojans();                /* 0x4A5ED0 */

    void    *vtable;                   /* +0x00: 0x5D7298 (no C++ virtuals: the vtable is the original's) */
    uint16_t priority[0x2B];           /* +0x04: 43 words, zeroed by the selector helpers (guess: per good) */
    int32_t  count;                    /* +0x5C: the number of entries used by the selector (guess) */
    uint8_t  ready;                    /* +0x60: 1 after the constructor */
};

static_assert(offsetof(CGoodTransportPriority, vtable) == 0x00, "CGoodTransportPriority layout");
static_assert(offsetof(CGoodTransportPriority, priority) == 0x04, "CGoodTransportPriority layout");
static_assert(offsetof(CGoodTransportPriority, count) == 0x5C, "CGoodTransportPriority layout");
static_assert(offsetof(CGoodTransportPriority, ready) == 0x60, "CGoodTransportPriority layout");

}

/* 0x4A5A60 (thiscall, ret 4): the constructor; returns this */
game::ecosector::CGoodTransportPriority * CC_THISCALL S4R_CGoodTransportPriority_Ctor(game::ecosector::CGoodTransportPriority *self, game::simulation::TribeKind tribe);
/* 0x4A5AE0, 0x4A5C20, 0x4A5D70, 0x4A5ED0 (thiscall, ret 0): the table of Romans, Mayans, Vikings and Trojans */
void CC_THISCALL S4R_CGoodTransportPriority_Romans(game::ecosector::CGoodTransportPriority *self);
void CC_THISCALL S4R_CGoodTransportPriority_Mayans(game::ecosector::CGoodTransportPriority *self);
void CC_THISCALL S4R_CGoodTransportPriority_Vikings(game::ecosector::CGoodTransportPriority *self);
void CC_THISCALL S4R_CGoodTransportPriority_Trojans(game::ecosector::CGoodTransportPriority *self);

#endif
