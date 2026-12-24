/*
 * TStaticConfigIntArray.cpp - the template TStaticConfigIntArray<N> of S4_Main.exe (see TStaticConfigIntArray.hpp)
 */
#include "s4.h"
#include "StoreVtable.hpp"
#include "config/TStaticConfigIntArray.hpp"
#include "config/CConfigVar.hpp"

namespace config {

/* 0x4B30C0, 0x48B430, 0x4F0970 (destructor body; thiscall, plain ret): the vtable 0x5C5A40 is stored at +0, nothing else */
void TStaticConfigIntArray::DestructBody()
{
    StoreVtable<0x005C5A40>(this);
}

/* 0x4B30A0, 0x48B410, 0x4F0950 (slot 9; thiscall, ret 4; returns this): call the body, then operator delete (0x5AFEF6, cdecl)
 * on this when bit 0 of the flags is set (test byte [esp+8], 1) */
TStaticConfigIntArray *TStaticConfigIntArray::DeletingDestructor(uint8_t flags)
{
    DestructBody();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x4B7950, 0x4B7960, 0x4F0C70, 0x4F0C80 (thiscall, plain ret): lea eax, [ecx+8] */
void *TStaticConfigIntArray::ReturnDataAddress()
{
    return reinterpret_cast<uint8_t *>(this) + 8;
}

/* 0x4B3040 ($07 instance; thiscall, ten stack arguments; ret 0x28; returns this): the base CConfigVar is constructed first with the
 * section, the key, 2 and 8 (0x599320, rebuilt as S4R_ConfigVarBase_ctor); then the vptr 0x5D7A6C is stored and v[i] goes to +8 + 4 * i.
 * Nothing else is written. */
TStaticConfigIntArray *TStaticConfigIntArray::Initialise(const char *section, const char *key, const int32_t (&v)[8])
{
    S4R_ConfigVarBase_ctor(reinterpret_cast<CConfigVar *>(this), section, key, 2, 8);
    for (uint32_t i = 0; i < 8; ++i)
        m_values[i] = v[i];
    m_vptr = reinterpret_cast<const void *>(0x005D7A6Cu);
    return this;
}

/* 0x4F0910 (the $03 instance; thiscall, six stack arguments; ret 0x18): the base CConfigVar is constructed with the section, the
 * key, 2 and 4 (0x599320, rebuilt as S4R_ConfigVarBase_ctor); then v[i] goes to +8 + 4 * i for i < 4, and the vptr 0x5E8B2C is
 * stored. Nothing else is written. */
TStaticConfigIntArray *TStaticConfigIntArray::Initialise(const char *section, const char *key, const int32_t (&v)[4])
{
    S4R_ConfigVarBase_ctor(reinterpret_cast<CConfigVar *>(this), section, key, 2, 4);
    for (uint32_t i = 0; i < 4; ++i)
        m_values[i] = v[i];
    m_vptr = reinterpret_cast<const void *>(0x005E8B2Cu);
    return this;
}

} /* namespace config */

/* 0x4F0910: thunk to the four-int TStaticConfigIntArray::Initialise (thiscall, six stack arguments, ret 0x18; eax = the object) */
config::TStaticConfigIntArray *CC_THISCALL S4R_TStaticConfigIntArray_Construct4(config::TStaticConfigIntArray *self, const char *section,
                                                                              const char *key, int32_t v0, int32_t v1, int32_t v2,
                                                                              int32_t v3)
{
    const int32_t values[4] = {v0, v1, v2, v3};
    config::TStaticConfigIntArray *const result = self->Initialise(section, key, values);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B3040: thunk to TStaticConfigIntArray::Initialise (thiscall, ten stack arguments, ret 0x28; eax = the object) */
config::TStaticConfigIntArray *CC_THISCALL S4R_TStaticConfigIntArray_Construct(config::TStaticConfigIntArray *self, const char *section,
                                                                             const char *key, int32_t v0, int32_t v1, int32_t v2,
                                                                             int32_t v3, int32_t v4, int32_t v5, int32_t v6,
                                                                             int32_t v7)
{
    const int32_t values[8] = {v0, v1, v2, v3, v4, v5, v6, v7};
    config::TStaticConfigIntArray *const result = self->Initialise(section, key, values);
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_THISCALL S4R_TStaticConfigIntArray_DeletingDestructor(config::TStaticConfigIntArray *self,
                                                                                    uint8_t flags)
{
    config::TStaticConfigIntArray *const result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_TStaticConfigIntArray_ReturnDataAddress(config::TStaticConfigIntArray *self)
{
    void *const result = self->ReturnDataAddress();
    S4R_NO_TAIL_JUMP();
    return result;
}
