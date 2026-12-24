/* game/objects/CVikingCatapult.hpp - CVikingCatapult (RTTI name; its mixin pair is at vtable 0x5C9F48). The Viking kind of the
   catapult: the object is a CCatapult, and this class holds no fields of its own that are named yet. Only the getter is
   rebuilt here: ReturnKindWord (0x464780) returns the dword at 0x62C214, a constant of the Viking kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CVIKINGCATAPULT_HPP
#define S4R_CVIKINGCATAPULT_HPP

#include "msvc6.h"

namespace msvc6 { class IStream; class OStream; }

namespace game::simulation {

class CVikingCatapult {
public:
    /* 0x4647D0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. CCatapult::ConstructForLoad (0x463850)
       runs first; then the kind's vtable 0x5C9F60 at +0x00, the mixin vtable 0x5C9F48 at the mixin (+0xB0), and the version (must be 1). */
    CVikingCatapult *ConstructForLoad(msvc6::IStream &stream);
    /* 0x464730 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the constructor of this kind. The catapult
       constructor 0x463700 (not hooked; called by address on this with the seven arguments) runs first. Then the
       kind's vtable 0x005C9F60 goes to +0 and the mixin vtable 0x005C9F48 to +0xB0. */
    CVikingCatapult *Construct(int32_t id, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5, uint32_t arg6,
                  uint32_t runSlot47Flag);
    /* 0x464780 (thiscall, no arguments; ret 0): returns the dword at 0x62C214 (the Viking kind's constant; the name is a guess) */
    uint32_t ReturnKindWord();
    /* 0x4647C0 (thiscall, no arguments; ret 0): the Viking body. A jump to CCatapult::DtorBody (0x463830) with the same this. */
    void DtorBody();
    /* 0x4647A0 (thiscall, one stack argument: the flags, ret 4): the scalar deleting destructor. DtorBody runs; when bit 0 of the
       flags is set the object is released by the free helper 0x464900 (called by address, cdecl: the object). Returns the object. */
    void *DeletingDestructor(uint32_t flags);
    /* 0x464900 (cdecl, one argument: the block; ret 0): the free of the block to the pool at 0x731EF8. The same code as
       util::BlockPool::FreeShipPool (0x4653A0), CRomanCatapult::FreeBlock and CWarShip::FreeBlock; kept as its own member. Static. */
    static void FreeBlock(void *block);
    /* 0x4649A0 (thiscall, no arguments; ret 0): returns the high nibble (bits 4 to 7) of the byte at +0x20 of the object, zero-extended */
    uint32_t ReturnByte20HighNibble();
    /* 0x464790 (thiscall, one stack argument, ret 4; virtual slot 39 of CVikingCatapult 0x5C9F60): does nothing; the argument is unused */
    void IgnoreArgument(uint32_t argument);
    /* 0x464940 (thiscall, no arguments; ret 0; virtual slot 51 of CVikingCatapult): with n = the dword at 0x5D78AC + 8 (1 when
       not positive) and r = 0x4B72F0 (cdecl, the owner's stat value A, called by address; the owner is the high nibble of the
       byte at +0x20), returns r >= n (unsigned) in al. The rest of eax is r's (setae writes only al). */
    uint32_t CompareOwnerStat();
    /* 0x464970 (thiscall, no arguments; ret 0; virtual slot 52 of CVikingCatapult): r / n with r and n as above (unsigned div). */
    uint32_t OwnerStatShare();
    /* 0x464860 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. CCatapult::Dump (0x463940)
       runs on this, then ' ' 1 ' '. */
    void Dump(msvc6::OStream &os);
};


}

uint32_t CC_THISCALL S4R_CVikingCatapult_ReturnKindWord(game::simulation::CVikingCatapult *self); /* 0x464780 (thiscall, ret 0) */
void CC_THISCALL S4R_CVikingCatapult_DtorBody(game::simulation::CVikingCatapult *self); /* 0x4647C0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CVikingCatapult_ReturnByte20HighNibble(game::simulation::CVikingCatapult *self); /* 0x4649A0 (thiscall, ret 0) */
void CC_THISCALL S4R_CVikingCatapult_IgnoreArgument(game::simulation::CVikingCatapult *self, uint32_t argument); /* 0x464790 (thiscall, ret 4) */
void *CC_THISCALL S4R_CVikingCatapult_DeletingDestructor(game::simulation::CVikingCatapult *self, uint32_t flags); /* 0x4647A0 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CVikingCatapult_CompareOwnerStat(game::simulation::CVikingCatapult *self); /* 0x464940 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CVikingCatapult_OwnerStatShare(game::simulation::CVikingCatapult *self); /* 0x464970 (thiscall, ret 0) */

void CC_THISCALL S4R_CVikingCatapult_Dump(game::simulation::CVikingCatapult *self, void *stream); /* 0x464860 (thiscall, ret 4) */
void CC_CDECL S4R_CVikingCatapult_FreeBlock_464900(void *block); /* 0x464900 (cdecl, ret 0) */

game::simulation::CVikingCatapult *CC_THISCALL S4R_CVikingCatapult_Construct(game::simulation::CVikingCatapult *self, int32_t id, uint32_t arg2, uint32_t arg3, uint32_t arg4,
                                 uint32_t arg5, uint32_t arg6, uint32_t runSlot47Flag); /* 0x464730 (thiscall, ret 0x1C) */

game::simulation::CVikingCatapult *CC_THISCALL S4R_CVikingCatapult_ConstructForLoad(game::simulation::CVikingCatapult *self, void *stream); /* 0x4647D0 (ret 4; returns this) */

#endif
