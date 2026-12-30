/* game/objects/CTrojanCatapult.hpp - CTrojanCatapult (the name is a guess: the Trojan kind of the catapult, its vtable pair is not
   matched by RTTI yet). The object is a CCatapult, and this class holds no fields of its own that are named yet. Only the
   body is rebuilt here: DtorBody (0x464C40) is a jump to the CCatapult base body (0x463830), so it forwards the call with the
   same object. Namespace game::simulation. */
#ifndef S4R_CTROJANCATAPULT_HPP
#define S4R_CTROJANCATAPULT_HPP

#include "msvc6.h"

namespace io::stream { class TextReader; class TextWriter; }

#include "game/objects/CCatapult.hpp"
namespace game::simulation {

class CTrojanCatapult final : public CCatapult {
public:
    /* The constructors, 0x464BC0 and 0x464C50: the base constructor, then the kind's vtable 0x5CA168 (and the mixin's
       0x5CA150); the destructor is the base's. */
    CTrojanCatapult(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CTrojanCatapult(io::stream::TextReader &stream);
    static void operator delete(void *block) { FreeBlock(block); }

    /* what this kind changes of the base's table */
    int SaveClassId() override;                                   /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1 */

    /* 0x464C50 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. CCatapult::ConstructForLoad (0x463850)
       runs first; then the kind's vtable 0x5CA168 at +0x00, the mixin vtable 0x5CA150 at the mixin (+0xB0), and the version (must be 1). */
    /* 0x464BC0 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the constructor of this kind. The catapult
       constructor 0x463700 (not hooked; called by address on this with the seven arguments) runs first. Then the
       kind's vtable 0x005CA168 goes to +0 and the mixin vtable 0x005CA150 to +0xB0. */
    /* 0x464C40 (thiscall, no arguments; ret 0): the Trojan body. A jump to CCatapult::DtorBody (0x463830) with the same this. */
    void DtorBody();
    /* 0x464C20 (thiscall, one stack argument: the flags, ret 4): the scalar deleting destructor. DtorBody runs; when bit 0 of the
       flags is set the object is released by the free helper 0x464D80 (called by address, cdecl: the object). Returns the object. */
    void *DeletingDestructor(uint32_t flags);
    /* 0x464D80 (cdecl, one argument: the block; ret 0): the free of the block to the pool at 0x731EF8. The same code as
       util::BlockPool::FreeShipPool (0x4653A0), CRomanCatapult::FreeBlock and CWarShip::FreeBlock; kept as its own member. Static. */
    static void FreeBlock(void *block);
    /* 0x464C10 (thiscall, no arguments; ret 0): returns the dword at 0x62C21C, a constant of the Trojan kind (the name is a guess) */
    uint32_t ReturnKindWord();
    /* 0x464CE0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. CCatapult::Dump (0x463940)
       runs on this, then ' ' 1 ' '. */
    void Dump(io::stream::TextWriter &os);
};


}

void CC_THISCALL S4R_CTrojanCatapult_DtorBody(game::simulation::CTrojanCatapult *self); /* 0x464C40 (thiscall, ret 0) */
void *CC_THISCALL S4R_CTrojanCatapult_DeletingDestructor(game::simulation::CTrojanCatapult *self, uint32_t flags); /* 0x464C20 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CTrojanCatapult_ReturnKindWord(game::simulation::CTrojanCatapult *self); /* 0x464C10 (thiscall, ret 0) */

void CC_THISCALL S4R_CTrojanCatapult_Dump(game::simulation::CTrojanCatapult *self, void *stream); /* 0x464CE0 (thiscall, ret 4) */
void CC_CDECL S4R_CTrojanCatapult_FreeBlock_464D80(void *block); /* 0x464D80 (cdecl, ret 0) */

game::simulation::CTrojanCatapult *CC_THISCALL S4R_CTrojanCatapult_Construct(game::simulation::CTrojanCatapult *self, int32_t x, uint32_t y, uint32_t player, uint32_t id,
                                 uint32_t type, uint32_t heading, uint32_t finished); /* 0x464BC0 (thiscall, ret 0x1C) */

game::simulation::CTrojanCatapult *CC_THISCALL S4R_CTrojanCatapult_ConstructForLoad(game::simulation::CTrojanCatapult *self, void *stream); /* 0x464C50 (ret 4; returns this) */

#endif
