/* game/CMapGeneratorHost_Sweep7.cpp - part of CMapGeneratorHost (sweep slice 7): the destructor body at 0x4F1750, which stores the
 * vtable and continues in Cleanup. The other members are in CMapGeneratorHost.cpp. Global namespace, like the class. */
#include "engine/ExeImage.hpp"
#include "game/CMapGeneratorHost.hpp"
#include "StoreVtable.hpp"

/* 0x4F1750 (thiscall, no arguments; ret 0): mov [ecx], 0x5E8DF8; jmp 0x4F17D0 (Cleanup). */
void CMapGeneratorHost::SetVtableAndCleanup()
{
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005E8DF8u)));
    Cleanup();
    S4R_NO_TAIL_JUMP();
}

/* hook entry point of 0x4F1750 (thiscall, no arguments; ret 0). */
void CC_THISCALL S4R_CMapGeneratorHost_SetVtableAndCleanup(CMapGeneratorHost *self)
{
    self->SetVtableAndCleanup();
    S4R_NO_TAIL_JUMP();
}
