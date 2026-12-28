/**
 * @file IScriptFile.cpp
 * @brief IScriptFile (namespace game::script): the scalar deleting destructor of the interface.
 */

/*
 * IScriptFile.cpp - the deleting destructor of IScriptFile (0x487B50, vtable 0x5D6634, slot 0). It stores the interface's
 * vtable and frees the object when bit 0 of the flags is set. Slot 1 and 2 are the data and size accessors, implemented by
 * CStdScriptFile (script/CStdScriptFile.cpp).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "game/script/IScriptFile.hpp"

using game::script::IScriptFile;

/* the game's vtable of IScriptFile (its slot 0 is the deleting destructor) */
#define VTBL_IScriptFile ((const void *)EXE_ADDRESS(0x005D6634))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

void *IScriptFile::DeletingDestructor(uint8_t flags)
{
    *reinterpret_cast<const void **>(this) = VTBL_IScriptFile;
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_IScriptFile_DeletingDestructor(IScriptFile *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x487B40 (thiscall, no arguments; ret 0): the base-part store of the vptr 0x5D6634 */
void IScriptFile::SetVtableOnly()
{
    StoreVtable(this, VTBL_IScriptFile);
}

void CC_THISCALL S4R_IScriptFile_SetVtableOnly(IScriptFile *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
