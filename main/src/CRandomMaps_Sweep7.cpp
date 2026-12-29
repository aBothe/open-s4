/* CRandomMaps_Sweep7.cpp - part of CRandomMaps (sweep slice 7): the entry at 0x4F1DB0, which in the exe stores the vtable and
 * continues in ReleaseOwned. The object has its own vptr now (set by the placement new of the startup thunk), so only the
 * release runs. The other members are in CRandomMaps.cpp. Global namespace, like the class. */
#include "CRandomMaps.hpp"

/* 0x4F1DB0 (thiscall, no arguments; ret 0): the exe's stub is "mov [ecx], 0x5E8EF8; jmp 0x4F1DC0 (ReleaseOwned)". */
void CRandomMaps::SetVtableAndReleaseOwned()
{
    ReleaseOwned();
}

/* hook entry point of 0x4F1DB0 (thiscall, no arguments; ret 0). */
void CC_THISCALL S4R_CRandomMaps_SetVtableAndReleaseOwned(CRandomMaps *self)
{
    self->CRandomMaps::SetVtableAndReleaseOwned();
    S4R_NO_TAIL_JUMP();
}
