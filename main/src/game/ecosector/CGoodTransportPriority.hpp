/* game/ecosector/CGoodTransportPriority.hpp - CGoodTransportPriority (RTTI name, vtable 0x5D7298), the sub-object of
   CEcoSector at +0x240: one priority per good (GoodKind), filled for the tribe from the TransportPriority configuration
   variables <TRIBE>_<GOOD>. Goods the tribe has no variable for stay 0. */
#ifndef S4R_CGOODTRANSPORTPRIORITY_HPP
#define S4R_CGOODTRANSPORTPRIORITY_HPP

#include "msvc6.h"
#include "config/CConfigVar.hpp"
#include "game/GoodKind.hpp"
#include "game/TribeKind.hpp"

namespace game::ecosector {

class CGoodTransportPriority {
public:
    CGoodTransportPriority *Construct(game::simulation::TribeKind tribe); /* 0x4A5A60 */
    void FillRomans();                 /* 0x4A5AE0 */
    void FillVikings();                /* 0x4A5C20 */
    void FillMayans();                 /* 0x4A5D70 */
    void FillTrojans();                /* 0x4A5ED0 */

    void    *vtable;                                        /* +0x00: 0x5D7298 (no C++ virtuals: the vtable is the original's) */
    uint16_t priority[game::simulation::kGoodKindCount];    /* +0x04: indexed by GoodKind */
    int32_t  count;                                         /* +0x5C: the number of goods the tribe has a priority for */
    uint8_t  ready;                                         /* +0x60: 1 after the constructor */

private:
    struct Entry {
        game::simulation::GoodKind         good;
        const config::CStaticConfigVarInt &var;
    };
    template <int N> void Fill(const Entry (&rows)[N]);
};

static_assert(sizeof(CGoodTransportPriority) == 0x64, "CGoodTransportPriority is 0x64 bytes: CEcoSector +0x240..+0x2A4");
static_assert(offsetof(CGoodTransportPriority, vtable) == 0x00, "CGoodTransportPriority layout");
static_assert(offsetof(CGoodTransportPriority, priority) == 0x04, "CGoodTransportPriority layout");
static_assert(offsetof(CGoodTransportPriority, count) == 0x5C, "CGoodTransportPriority layout");
static_assert(offsetof(CGoodTransportPriority, ready) == 0x60, "CGoodTransportPriority layout");

}

/* 0x4A5A60 (thiscall, ret 4): the constructor; returns this */
game::ecosector::CGoodTransportPriority * CC_THISCALL S4R_CGoodTransportPriority_Ctor(game::ecosector::CGoodTransportPriority *self, game::simulation::TribeKind tribe);
/* 0x4A5AE0, 0x4A5C20, 0x4A5D70, 0x4A5ED0 (thiscall, ret 0): the table of Romans, Vikings, Mayans and Trojans */
void CC_THISCALL S4R_CGoodTransportPriority_Romans(game::ecosector::CGoodTransportPriority *self);
void CC_THISCALL S4R_CGoodTransportPriority_Vikings(game::ecosector::CGoodTransportPriority *self);
void CC_THISCALL S4R_CGoodTransportPriority_Mayans(game::ecosector::CGoodTransportPriority *self);
void CC_THISCALL S4R_CGoodTransportPriority_Trojans(game::ecosector::CGoodTransportPriority *self);

#endif
