/* game/objects/CVikingWarShip.hpp - CVikingWarShip (RTTI name; primary vtable 0x5CB448, slot 0). The Viking kind of the warship:
   the object is a CWarShip, and this class holds no fields of its own that are named yet. The kind getter, the destructor and the save writer are rebuilt:
   ReturnKindWord (0x46D9A0) returns the dword at 0x62C514, a constant of the Viking kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CVIKINGWARSHIP_HPP
#define S4R_CVIKINGWARSHIP_HPP

#include "msvc6.h"

namespace io::stream { class TextReader; class TextWriter; }

#include "game/objects/CWarShip.hpp"
namespace game::simulation {

class CVikingWarShip final : public CWarShip {
public:
    /* The constructors, 0x46D950 and 0x46D9F0: the base constructor, then the kind's vtable 0x5CB448 (and the mixin's
       0x5CB430); the destructor is the base's. */
    CVikingWarShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CVikingWarShip(io::stream::TextReader &stream);

    /* what this kind changes of the base's table */
    int SaveClassId() override;                                   /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1 */
    void VirtualAddByte6B(uint32_t amount) override;              /* 39: 0x46D9B0 */
    uint32_t VirtualHasByte6B() override;                          /* 51: 0x46DAB0 */
    uint32_t VirtualReadByte6B() override;                         /* 52 */
    uint32_t VirtualSlot53() override;                             /* 53: 0x46DB10 */

    /* 0x0046D950 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the constructor of this kind. The warship
       constructor 0x46CE80 (thiscall, seven arguments, ret 0x1C; not rebuilt, called by address) runs first. Then the
       kind's vtable 0x005CB448 goes to +0 and the mixin vtable 0x005CB430 to +0xA8. */
    /* 0x46DA80 (thiscall, one stack argument: the stream; ret 4; virtual slot 1): CWarShip::SaveKindRecord. */
    void Save(io::stream::TextWriter &stream);
    /* 0x46D9A0 (thiscall, no arguments; ret 0; virtual slot 0 of CVikingWarShip 0x5CB448): returns the dword at 0x62C514 (the
       Viking kind's constant; the name is a guess) */
    /* 0x46D9F0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor of the Viking kind. See
       CWarShip::LoadKindRecord: the vtable 0x5CB448 and the mixin's 0x5CB430. */
    uint32_t ReturnKindWord();
    /* 0x46D9C0 (thiscall, one stack argument: the flags, ret 4): the scalar deleting destructor. DtorBody (0x46D9E0, a jump to
       CWarShip::DtorBody) runs; when bit 0 of the flags is set the object is released by the free helper 0x46D170 (called by
       address, cdecl: the object). Returns the object. */
    void *DeletingDestructor(uint32_t flags);
    /* 0x46D9B0 (thiscall, one argument, unused; ret 4; a vtable slot of CVikingWarShip, 0x5CB4E4): nothing. The original's body is a
       plain ret 4, so the eax it leaves is the caller's; a void port (the same as the other no-op slots). The name is a guess. */
    void NoOpArg(int32_t unused);
    /* 0x46DAB0 (thiscall, no arguments; ret 0; a vtable slot, 0x5CB514): with n = the dword at 0x5D78AC + 8 (1 when not positive) and
       r = 0x4B72F0 (cdecl, the owner's mana, called by address), returns the bool r >= n in al. The rest of eax is r's. */
    uint32_t CompareOwnerStat();
    /* 0x46DAE0 (thiscall, no arguments; ret 0; a vtable slot, 0x5CB518): r / n, with r and n as above (unsigned division). */
    uint32_t OwnerStatShare();
    /* 0x46DB10 (thiscall, no arguments; ret 0; a vtable slot, 0x5CB51C): returns the result of 0x4B7500 (cdecl, one argument: the owner
       player) for the owner player. The name is a guess. */
    uint32_t OwnerStatValue();
};

}

game::simulation::CVikingWarShip *CC_THISCALL S4R_CVikingWarShip_ConstructForLoad(game::simulation::CVikingWarShip *self, void *stream); /* 0x46D9F0 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CVikingWarShip_ReturnKindWord(game::simulation::CVikingWarShip *self); /* 0x46D9A0 (thiscall, ret 0) */
void *CC_THISCALL S4R_CVikingWarShip_DeletingDestructor(game::simulation::CVikingWarShip *self, uint32_t flags); /* 0x46D9C0 (thiscall, ret 4) */
void CC_THISCALL S4R_CVikingWarShip_NoOpArg(game::simulation::CVikingWarShip *self, int32_t unused); /* 0x46D9B0 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CVikingWarShip_CompareOwnerStat(game::simulation::CVikingWarShip *self); /* 0x46DAB0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CVikingWarShip_OwnerStatShare(game::simulation::CVikingWarShip *self); /* 0x46DAE0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CVikingWarShip_OwnerStatValue(game::simulation::CVikingWarShip *self); /* 0x46DB10 (thiscall, ret 0) */
void CC_THISCALL S4R_CVikingWarShip_Save(game::simulation::CVikingWarShip *self, io::stream::TextWriter *stream); /* 0x46DA80 (thiscall, ret 4) */

game::simulation::CVikingWarShip *CC_THISCALL S4R_CVikingWarShip_Construct(game::simulation::CVikingWarShip *self, int32_t x, uint32_t y, uint32_t player, uint32_t id,
                                 uint32_t type, uint32_t heading, uint32_t finished); /* 0x0046D950 (thiscall, ret 0x1C) */

#endif
