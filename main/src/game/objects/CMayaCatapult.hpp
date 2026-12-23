/* game/objects/CMayaCatapult.hpp - CMayaCatapult (RTTI name; its mixin pair is at vtable 0x5CA04C). The Maya kind of the
   catapult: the object is a CCatapult, and this class holds no fields of its own that are named yet. Only the getter is
   rebuilt here: ReturnKindWord (0x464A00) returns the dword at 0x62C218, a constant of the Maya kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CMAYACATAPULT_HPP
#define S4R_CMAYACATAPULT_HPP

#include "msvc6.h"

namespace msvc6 { class OStream; }

namespace game::simulation {

class CMayaCatapult {
public:
    /* 0x464A00 (thiscall, no arguments; ret 0): returns the dword at 0x62C218 (the Maya kind's constant; the name is a guess) */
    uint32_t ReturnKindWord();
    /* 0x464A40 (thiscall, no arguments; ret 0): the Maya body. A jump to CCatapult::DtorBody (0x463830) with the same this. */
    void DtorBody();
    /* 0x464A20 (thiscall, one stack argument: the flags, ret 4): the scalar deleting destructor. DtorBody runs; when bit 0 of the
       flags is set the object is released by the free helper 0x464B80 (called by address, cdecl: the object). Returns the object. */
    void *DeletingDestructor(uint32_t flags);
    /* 0x464B80 (cdecl, one argument: the block; ret 0): the free of the block to the pool at 0x731EF8. The same code as
       util::BlockPool::FreeShipPool (0x4653A0), CRomanCatapult::FreeBlock and CWarShip::FreeBlock; kept as its own member. Static. */
    static void FreeBlock(void *block);
    /* 0x464A10 (thiscall, no arguments; ret 0; virtual slot 57 of CMayaCatapult 0x5CA064): returns 8, the class constant of the
       Maya kind (the catapult base's constant is 4, see CCatapult) */
    uint32_t ClassConstant();
    /* 0x464AE0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. CCatapult::Dump (0x463940)
       runs on this, then ' ' 1 ' '. */
    void Dump(msvc6::OStream &os);
};


}

uint32_t CC_THISCALL S4R_CMayaCatapult_ReturnKindWord(game::simulation::CMayaCatapult *self); /* 0x464A00 (thiscall, ret 0) */
void CC_THISCALL S4R_CMayaCatapult_DtorBody(game::simulation::CMayaCatapult *self); /* 0x464A40 (thiscall, ret 0) */
void *CC_THISCALL S4R_CMayaCatapult_DeletingDestructor(game::simulation::CMayaCatapult *self, uint32_t flags); /* 0x464A20 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CMayaCatapult_ClassConstant(game::simulation::CMayaCatapult *self); /* 0x464A10 (thiscall, ret 0) */

void CC_THISCALL S4R_CMayaCatapult_Dump(game::simulation::CMayaCatapult *self, void *stream); /* 0x464AE0 (thiscall, ret 4) */
void CC_CDECL S4R_CMayaCatapult_FreeBlock_464B80(void *block); /* 0x464B80 (cdecl, ret 0) */

#endif
