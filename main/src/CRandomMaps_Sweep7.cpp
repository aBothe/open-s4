/* CRandomMaps_Sweep7.cpp - part of CRandomMaps (sweep slice 7): the destructor body at 0x4F1DB0, which stores the vtable and
 * continues in ReleaseOwned. The other members are in CRandomMaps.cpp. Global namespace, like the class. */
#include "engine/ExeImage.hpp"
#include "CRandomMaps.hpp"
#include "StoreVtable.hpp"

/* 0x4F1DB0 (thiscall, no arguments; ret 0): mov [ecx], 0x5E8EF8; jmp 0x4F1DC0 (ReleaseOwned). */
void CRandomMaps::SetVtableAndReleaseOwned()
{
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005E8EF8u)));
    ReleaseOwned();
    S4R_NO_TAIL_JUMP();
}

/* hook entry point of 0x4F1DB0 (thiscall, no arguments; ret 0). */
void CC_THISCALL S4R_CRandomMaps_SetVtableAndReleaseOwned(CRandomMaps *self)
{
    self->SetVtableAndReleaseOwned();
    S4R_NO_TAIL_JUMP();
}
