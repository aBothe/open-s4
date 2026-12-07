/* game/CEcoSectorManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CECOSECTORMANAGER_HPP
#define S4R_CECOSECTORMANAGER_HPP

#include "msvc6.h"
#include "util/SUShortVector.hpp"

/* CEcoSectorManager.cpp */

/* The manager of all eco sectors at 0x779890 (the class name is not known: it has no RTTI of its own
   under an Eco / Sector name; named after its job). Per player p (1..8) it keeps the settlers taken from
   the sectors for building work in ids[p]. */
namespace game {
class CEcoSectorManager {
public:
    void Update();                       /* 0x49fee0: every 32nd tick */
    void Step();                         /* 0x4a1190: trim or fill each player's ids to the wanted size */
    int  Value(int player);              /* 0x4a1620: the player's eco value */

    char          pad0[0x10014];
    int           tickCounter;           /* +0x10014 */
    int           base[9];               /* +0x10018: a value per player (index 0 unused) */
    SUShortVector ids[9];                /* +0x1003C: index 0 unused */
};
}

void CC_THISCALL S4R_CEcoSectorManager_Update(CEcoSectorManager *self);
void CC_THISCALL S4R_CEcoSectorManager_Step(CEcoSectorManager *self);
int  CC_THISCALL S4R_CEcoSectorManager_Value(CEcoSectorManager *self, int player);
#endif
