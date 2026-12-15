/**
 * @file CAIConfigInt.cpp
 * @brief CAIConfigInt (namespace game::ai::config): the integer configuration variable of the AI (CAIConfigInt.hpp).
 */

/*
 * CAIConfigInt.cpp - rebuilt slots of CAIConfigInt (vtable 0x5C5A14). The constructor 0x431150 and the slot 2 (0x431180) stay
 * original. The base destructor body 0x431300 (the store of the base vtable 0x5C5A40) is inlined into the deleting destructor.
 * The float conversion of slot 7 is the plain (int) cast, the truncation that the game's _ftol (0x5B043E) performs; NaN and
 * out-of-range inputs are not checked against _ftol's result, and no game path reaches them.
 */
#include "s4.h"
#include "game/ai/config/CAIConfigInt.hpp"

using game::ai::config::CAIConfigInt;

namespace {

/* the base class's vtable, set by the destructor (0x431300) */
const void *const kVtableBase = reinterpret_cast<const void *>(0x005C5A40);

}

/* 0x431290 (slot 0): returns the value (mov eax, [ecx+8]; ret) */
int32_t CC_THISCALL S4R_CAIConfigInt_GetValue(CAIConfigInt *self)
{
    return self->m_value;
}

/* 0x4312A0 (slot 1): returns the value as a float on the x87 stack (fild [ecx+8]; ret) */
float CC_THISCALL S4R_CAIConfigInt_GetFloat(CAIConfigInt *self)
{
    return static_cast<float>(self->m_value);
}

/* 0x431260 (slot 3): returns 0 (xor eax, eax; ret) */
uint32_t CC_THISCALL S4R_CAIConfigInt_ReturnZeroSlot3(CAIConfigInt *)
{
    return 0;
}

/* 0x431250 (slot 4): returns 0 (xor eax, eax; ret) */
uint32_t CC_THISCALL S4R_CAIConfigInt_ReturnZeroSlot4(CAIConfigInt *)
{
    return 0;
}

/* 0x431280 (slot 5): ret 4, no body */
void CC_THISCALL S4R_CAIConfigInt_NoOpSlot5(CAIConfigInt *, uint32_t)
{
}

/* 0x431270 (slot 6): ret 4, no body */
void CC_THISCALL S4R_CAIConfigInt_NoOpSlot6(CAIConfigInt *, uint32_t)
{
}

/* 0x4312C0 (slot 7): the float argument, truncated (fld [esp+4]; call _ftol; mov [esi+8], eax; ret 4) */
void CC_THISCALL S4R_CAIConfigInt_SetFromFloat(CAIConfigInt *self, float value)
{
    self->m_value = static_cast<int32_t>(value);
}

/* 0x4312B0 (slot 8): mov eax, [esp+4]; mov [ecx+8], eax; ret 4 */
void CC_THISCALL S4R_CAIConfigInt_SetValue(CAIConfigInt *self, int32_t value)
{
    self->m_value = value;
}

/* 0x4312E0 (slot 9): scalar deleting destructor. The base destructor 0x431300 stores the base vtable, then the object is
 * deleted when flags bit 0 is set (test byte [esp+8], 1; call 0x5AFEF6). Returns the object. */
CAIConfigInt *CC_THISCALL S4R_CAIConfigInt_DeletingDestructor(CAIConfigInt *self, int32_t flags)
{
    self->m_vptr = kVtableBase;
    if (flags & 1)
        operator delete(self);
    return self;
}
