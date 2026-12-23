/* game/roles/piles/PileConstants.hpp - the game addresses and the original functions that the pile roles share
   (CDeliverPileRole, CProductionPileRole, CStoragePileRole, CTradePileRole, CAnyWherePileRole, CBuildingSitePileRole).
   The per-role values (type ids, event types, states) stay in each role's .cpp. */
#ifndef S4R_ROLES_PILES_PILECONSTANTS_HPP
#define S4R_ROLES_PILES_PILECONSTANTS_HPP

#include "game/map/TileRecord.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"

namespace game {
namespace roles {
namespace piles {

/* game globals */
/* the table of the eco sectors that the records point to (CEcoSectorManager's g_ecoSectorObjects, 0x7798A4) */
/* the object id of each map cell (index = cell) */

/* the index of the target of a tile record: its ecoSector */
inline unsigned PileTargetIndex(unsigned id)
{
    return ::game::map::TileRecord::At(id).EcoSector();
}

/* the object of a target index */
inline void *PileTargetOf(unsigned index)
{
    return reinterpret_cast<void **>(game::ecosector::CEcoSectorManager::Instance().slots)[index];
}

}
}
}


#endif
