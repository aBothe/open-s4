/* game/CObjectManager.hpp - CObjectManager (a guess, no RTTI: the object manager whose object is the pointer at 0xA32A2C; the
   calls of the object table's ids go through it). Only the two methods used by the release path are here: 0x476070
   (Update, kept original: it is the manager's own code, a boundary) and 0x455550 (ReleaseId: Update with value 0). */
#ifndef S4R_COBJECTMANAGER_HPP
#define S4R_COBJECTMANAGER_HPP

#include "msvc6.h"

namespace game::simulation {

class CObjectManager {
public:
    /* the object: the pointer stored at 0xA32A2C (the manager's address is the value, not the address) */
    static void *Current();

    /* 0x476070 (thiscall, two stack arguments: the id and the value; ret 8): the manager's update of an id. Kept original
       (the boundary); called through its address. */
    static void Update(int id, int value);

    /* 0x455550 (thiscall, one stack argument: the id; ret 4; the caller's ecx is not used): Update(id, 0) on the manager */
    static void ReleaseId(int id);
};

}

/* the hook entry for 0x455550 (thiscall: the caller's ecx comes first and is not used; the id is the stack argument) */
void CC_THISCALL S4R_CObjectManager_ReleaseId(void *unusedEcx, int id);

#endif
