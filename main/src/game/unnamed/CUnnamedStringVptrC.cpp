/* game/unnamed/CUnnamedStringVptrC.cpp - 0x590BE0, the body of the destructor of CUnnamedStringVptrC */
#include "engine/ExeImage.hpp"
#include "game/unnamed/CUnnamedStringVptrC.hpp"
#include "StoreVtable.hpp"

namespace game::unnamed {

/* 0x590BE0: the string is released, then the base part's vptr 0x604CDC is stored (the original calls 0x594070 for it) */
void CUnnamedStringVptrC::Body()
{
    textAt04.ReleaseShared();
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x00604cdcu)));
}

} /* namespace game::unnamed */

/* 0x590BE0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CUnnamedStringVptrC_Body(game::unnamed::CUnnamedStringVptrC *self)
{
    self->Body();
    S4R_NO_TAIL_JUMP();
}
