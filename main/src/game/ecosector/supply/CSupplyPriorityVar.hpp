/* game/ecosector/supply/CSupplyPriorityVar.hpp - CSupplyPriorityVar (name is a guess): a configuration variable of the section
   BUILDINGSUPPLYPRIORITY, constructed by 0x48B3C0 (vtable 0x5D68E0): six ints after the CConfigVar base. */
#ifndef S4R_CSUPPLYPRIORITYVAR_HPP
#define S4R_CSUPPLYPRIORITYVAR_HPP

#include "config/CConfigVar.hpp"
#include "game/TribeKind.hpp"

namespace game::ecosector::supply {

struct CSupplyPriorityVar : config::CConfigVar {
    int m_shared;       /* +0x08: what InitCommon reads, the same for every tribe */
    int m_byTribe[5];   /* +0x0C: indexed by TribeKind; the DarkTribe slot (+0x18) is never read */

    int For(game::simulation::TribeKind tribe) const { return m_byTribe[static_cast<int>(tribe)]; }
};

static_assert(sizeof(CSupplyPriorityVar) == 0x20, "CSupplyPriorityVar is 0x20 bytes");

}

#endif
