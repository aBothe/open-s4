/* game/roles/piles/PileRoleFactory.hpp - the pile role factory of the creation (CPileManager::Create, 0x41B1D0): the role object
   of a kind, 0x41B2D0. The load factory 0x41B4D0 (with the stream) is a different function and stays original (see CPile.cpp). */
#ifndef S4R_PILEROLEFACTORY_HPP
#define S4R_PILEROLEFACTORY_HPP

#include "msvc6.h"

/* PileRoleFactory.cpp */

namespace game::roles {
class IPileRole;
}

namespace game::roles::piles {

/* 0x41B2D0 (cdecl, one argument: the kind; ret 0): the new pile role of the kind, or NULL when the allocation fails. The kinds
   0 to 5 are CProductionPileRole (0x5C3C20), CDeliverPileRole (0x5C3958), CStoragePileRole (0x5C3BCC), CAnyWherePileRole
   (0x5C36B4), CTradePileRole (the constructor 0x41C480, 0x14 bytes) and CBuildingSitePileRole (0x5C3830). The eight-byte
   roles get the word at +4 cleared and then the vtable. Any other kind reports an internal error (BBSupportDbgReport) and
   breaks into the debugger (int3), then returns NULL. The original's EH frame (handler 0x5B207B, no catch) is not reproduced. */
IPileRole *CreatePileRole(unsigned kind);

}

/* the hook entry (cdecl, one argument) */
game::roles::IPileRole *CC_CDECL S4R_PileRoleFactory_Create(unsigned kind);

#endif
