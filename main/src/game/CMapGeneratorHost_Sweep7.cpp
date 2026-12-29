/* game/CMapGeneratorHost_Sweep7.cpp - part of CMapGeneratorHost (sweep slice 7): the stub at 0x4F1750. The original stores the exe
 * vtable and continues in Cleanup; the rebuilt object already has its own vptr from the constructor, so only the cleanup runs.
 * The other members are in CMapGeneratorHost.cpp. Global namespace, like the class. */
#include "game/CMapGeneratorHost.hpp"

/* 0x4F1750 (thiscall, no arguments; ret 0): the cleanup (the vptr store of the exe is not needed any more). */
void CMapGeneratorHost::SetVtableAndCleanup()
{
    Cleanup();
    S4R_NO_TAIL_JUMP();
}

/* hook entry point of 0x4F1750 (thiscall, no arguments; ret 0). */
void CC_THISCALL S4R_CMapGeneratorHost_SetVtableAndCleanup(CMapGeneratorHost *self)
{
    self->CMapGeneratorHost::SetVtableAndCleanup();
    S4R_NO_TAIL_JUMP();
}
