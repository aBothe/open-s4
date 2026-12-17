/* game/objects/CMushroom.hpp - a mushroom of the decorative objects (RTTI CMushroom, vtable 0x5C2910), derived from ObjectBase.
   Rebuilt and hooked: the class word of slot 0 (0x4114A0, ClassWord; the dword at 0x626C64), the scalar deleting destructor
   of slot 2 (0x4114B0, ScalarDeleting; the pool free is CDecoObjects::FreeBlock, 0x40DD40) and the destructor
   helper 0x411560 (Destruct: the vtable store, then the decorative interface's destructor 0x40D800).
   Not rebuilt (still original): the save of slot 1 (0x411630), the load and the other slots (0x4114B0 is the only
   other one of this group; 0x411790, 0x411900, 0x411960, 0x40D6E0, ...). */
#ifndef S4R_CMUSHROOM_HPP
#define S4R_CMUSHROOM_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

class CMushroom : public ObjectBase {
public:
    /* 0x4114A0 (thiscall, no arguments; ret 0): virtual slot 0. The dword at 0x626C64 */
    int ClassWord();
    /* 0x4114B0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct; with bit 0
       of the flags the object goes back to the deco pool. Returns the object. */
    CMushroom *ScalarDeleting(unsigned flags);

    /* 0x411960 (thiscall, one argument; ret 4; virtual slot 6): returns the constant 1 */
    int32_t ReturnOne(int32_t unused);
    /* 0x411560 (thiscall, no arguments; ret 0): sets the vtable to CMushroom's and runs the decorative interface's destructor */
    void Destruct();
};

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CMushroom_ClassWord(game::simulation::CMushroom *self);
game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_ScalarDeleting(game::simulation::CMushroom *self, unsigned flags);
int32_t CC_THISCALL S4R_CMushroom_ReturnOne(game::simulation::CMushroom *self, int32_t unused);
void CC_THISCALL S4R_CMushroom_Destruct(game::simulation::CMushroom *self);

#endif
