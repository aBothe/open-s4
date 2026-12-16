/* game/objects/CShip.hpp - the ship base of the map (vtable 0x5CA4E4; the transport and the ferry ship derive from it, and it from CVehicle).
   Its step 0x467600 is the shared ship step: two flags of the game (bytes 0x794C02 and 0x794BCC) run the helper 0x470E50 (not
   rebuilt) first; the helper 0x46A020 (not rebuilt) runs next. A ship with a non-zero byte at +0x65 runs its virtual slot 46 (vtable
   +0xB8, not named yet); otherwise the sprite of the ship is drawn through the graphics object at 0xA32A1C (resources::CGfxManager, the
   rebuilt GfxGetImage30) and the globals 0x732F60..0x732F65, 0x732CAE, 0x732CAC and 0x732CF4 are set from the ship's fields.
   The step returns 0x732C98. The layout of the ship's own fields is not decoded; the offsets are named by their use in the step. */
#ifndef S4R_CSHIP_HPP
#define S4R_CSHIP_HPP

#include "msvc6.h"
#include "msvc6_stream.h"
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

class CShip : public CVehicle {
public:
    /* 0x467600 (thiscall, no arguments; ret 0): the shared ship step, virtual slot of CShip 0x5CA4E4 (not known; called by the
       ship's own slot 5). Returns 0x732C98. */
    void *Step();

    /* 0x467500 (thiscall; ret 0): the destructor. The vtable is set to CShip 0x5CA4E4 by the compiler; the base destructor
       0x469250 (CVehicle, not rebuilt) finishes the object. */
    ~CShip();

    /* 0x467510 (thiscall, one argument: the stream; ret 4): the load constructor of a ship from a save. The base load 0x469300
       (CVehicle, not rebuilt) runs first, then the vtable CShip 0x5CA4E4, the version (must be 1, else the invalid-map
       exception of the original is thrown) and one int at +0xA4. */
    CShip *ConstructForLoad(msvc6::IStream &stream);

    /* 0x4675A0 (thiscall, one argument: the stream; ret 4): the save side of the ship. The base writer 0x469610 (CVehicle,
       not rebuilt) runs first; then the fields as ' ' 1 ' ' (the int at +0xA4) ' ', the mirror of ConstructForLoad
       (version 1, then the int). Its throw is not part of the write. */
    void Write(msvc6::OStream &stream);
};

}

/* the hook entries (thiscall) */
void *CC_THISCALL S4R_CShip_Step(game::simulation::CShip *self);
game::simulation::CShip *CC_THISCALL S4R_CShip_ConstructForLoad(game::simulation::CShip *self, msvc6::IStream *stream);
void CC_THISCALL S4R_CShip_Write(game::simulation::CShip *self, msvc6::OStream *stream);
void CC_THISCALL S4R_CShip_Dtor(game::simulation::CShip *self);
/* 0x4674E0 (thiscall, one argument: the flags, bit 0 frees the object; ret 4): the deleting destructor */
game::simulation::CShip *CC_THISCALL S4R_CShip_DeletingDtor(game::simulation::CShip *self, int flags);

#endif
