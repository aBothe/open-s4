/* game/unnamed/CUnnamedStringVptrC.hpp - a class without a known name (the name is a guess from the layout). Its vptr at
   +0x00 is the base-part vptr 0x604CDC of CUnnamedVptrB (the body stores it last, as the base destructor 0x594070 does);
   its own vtable is not known. The narrow string at +0x04 is its only other field. The body 0x590BE0 (thiscall, no
   arguments; ret 0) releases the string and then stores the vptr; the scalar deleting destructor 0x590DB0 calls it by
   address (XmlNodeScalarDtors.cpp). */
#ifndef S4R_GAME_UNNAMED_CUNNAMEDSTRINGVPTRC_HPP
#define S4R_GAME_UNNAMED_CUNNAMEDSTRINGVPTRC_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game::unnamed {

struct CUnnamedStringVptrC {
    uint32_t           vptrAt00; /* +0x00: stored by Body (0x604CDC) */
    msvc6::MsvcString  textAt04; /* +0x04 */

    /* 0x590BE0 (thiscall, no arguments; ret 0): releases the string through its reference count, then stores the base vptr */
    void Body();
};

static_assert(sizeof(CUnnamedStringVptrC) == 0x14, "CUnnamedStringVptrC is 0x14 bytes");
static_assert(offsetof(CUnnamedStringVptrC, textAt04) == 0x04, "CUnnamedStringVptrC::textAt04");

} /* namespace game::unnamed */

/* hook thunk of CUnnamedStringVptrC::Body (0x590BE0) */
void CC_THISCALL S4R_CUnnamedStringVptrC_Body(game::unnamed::CUnnamedStringVptrC *self);

#endif
