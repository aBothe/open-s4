/**
 * @file CConfigVar.cpp
 * @brief CConfigVar, CStaticConfigVarInt
 * @details
 *   CConfigVar / CStaticConfigVarInt: the 219 global configuration variables of the game (table:
 */

/*
 * CConfigVar.cpp - CConfigVar / CStaticConfigVarInt: the 219 global configuration variables of the game (table:
 * configvars.inc): construction, destruction and the static initializers that register them
 */
#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "config/ConfigVarInits.hpp"
#include "config/CConfigVar.hpp"
#include "config/CConfigVarInt.hpp"
#include "config/CConfigVarFloat.hpp"
#include "config/CConfigManager.hpp"

using config::CConfigVar;
using config::CStaticConfigVarInt;

/* ------------------------------------------------------------------------ */
/* CConfigVar / CStaticConfigVarInt                                          */
/* ------------------------------------------------------------------------ */

/* 0x599320 */
CConfigVar::CConfigVar(const char *section, const char *key, int a, int b)
{
    m_flag5 = (uint8_t)a;
    m_valid = 1;
    m_flag6 = (uint8_t)b;
    m_flag7 = 0;
    S4R_GetConfig()->Register(section, key, this);
}

/* 0x4498C0 */
CStaticConfigVarInt::CStaticConfigVarInt(const char *section, const char *key, int def)
    : CConfigVar(section, key, 1, 1)
{
    m_value = def;
}

/* 0x449910 - the vtable of CConfigVar is set back (by the inlined base destructor) */
CStaticConfigVarInt::~CStaticConfigVarInt() {}

/* Entry points for the hooks: original code calls the constructors and destructors directly
 * (CConfigVar's constructor also from other derived classes such as CAIConfigInt). */
CConfigVar *CC_THISCALL S4R_ConfigVarBase_ctor(CConfigVar *self, const char *section, const char *key, int a, int b)
{
    return new (self) CConfigVar(section, key, a, b);
}

CStaticConfigVarInt *CC_THISCALL S4R_ConfigVar_ctor(CStaticConfigVarInt *self, const char *section, const char *key, int def)
{
    return new (self) CStaticConfigVarInt(section, key, def);
}

void CC_THISCALL S4R_ConfigVar_dtor(CStaticConfigVarInt *self) { self->~CStaticConfigVarInt(); }

/* 0x4498F0 - scalar deleting destructor (slot 0 of the original vtable 0x5C6E78) */
CStaticConfigVarInt *CC_THISCALL S4R_ConfigVar_DeletingDtor(CStaticConfigVarInt *self, int flags)
{
    self->~CStaticConfigVarInt();
    if (flags & 1)
        operator delete(self);
    return self;
}

/* ------------------------------------------------------------------------ */
/* CConfigVar's own vtable slots (0x5C5A40): the defaults of every variable */
/* ------------------------------------------------------------------------ */

/* 0x431310 (slot 0): xor eax, eax; ret */
int32_t CC_THISCALL S4R_CConfigVar_ReturnZeroSlot0(CConfigVar *self)
{
    const int32_t result = self->CConfigVar::IntValue();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x431320 (slot 1): fld dword ptr [0x5C5168] (0.0); ret */
float CC_THISCALL S4R_CConfigVar_ReturnZeroFloatSlot1(CConfigVar *self)
{
    const float result = self->CConfigVar::FloatValue();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x431260 (slot 3): xor eax, eax; ret */
uint32_t CC_THISCALL S4R_CConfigVar_ReturnZeroSlot3(CConfigVar *)
{
    return 0;
}

/* 0x431250 (slot 4): xor eax, eax; ret */
uint32_t CC_THISCALL S4R_CConfigVar_ReturnZeroSlot4(CConfigVar *)
{
    return 0;
}

/* 0x431280 (slot 5): ret 4, no body */
void CC_THISCALL S4R_CConfigVar_NoOpSlot5(CConfigVar *, uint32_t)
{
}

/* 0x431270 (slot 6): ret 4, no body */
void CC_THISCALL S4R_CConfigVar_NoOpSlot6(CConfigVar *, uint32_t)
{
}

/* 0x431340 (slot 7): ret 4, no body */
void CC_THISCALL S4R_CConfigVar_NoOpSlot7(CConfigVar *, uint32_t)
{
}

/* 0x431330 (slot 8): ret 4, no body */
void CC_THISCALL S4R_CConfigVar_NoOpSlot8(CConfigVar *, uint32_t)
{
}

/* the barrier keeps the compiler from dropping the store of the base vtable: a destroyed static variable must read as a
 * plain CConfigVar afterwards, as in the original */
CConfigVar::~CConfigVar()
{
    S4R_NO_TAIL_JUMP();
}

/* 0x431180 (slot 2): the default value of the variable is the empty string at 0x6829C4, so the original's copy of n bytes
 * (n = 0) and its grow and throw paths are not reached. Here: the out string is cleared, then tidied with keep = true
 * (_Tidy, the import 0x5C153C in the original), the same calls in the same order as the original. */
msvc6::MsvcString *CConfigVar::StringValue(msvc6::MsvcString *out)
{
    out->allocator = (uint8_t)(uintptr_t)out; /* quirk of the original kept: the low byte of the out pointer */
    out->ptr = 0;
    out->len = 0;
    out->res = 0;
    out->Tidy(true);
    return out;
}

void CC_THISCALL S4R_CConfigVar_DtorBody(CConfigVar *self)
{
    self->SetVtableOnly();
}

/* 0x431300, 0x48B430, 0x4B30C0, 0x4F0970, 0x5996C0, 0x5996F0, 0x599770, 0x5997E0 and 0x599C90 (thiscall, ret 0): the base-part
   store of the vptr 0x5C5A40 and nothing else. */
void CConfigVar::SetVtableOnly()
{
    ::new (this) CConfigVar(KeepFields{});
}

/* the once-guard of the static initialisers (see the declaration): the flag bit is tested, set, and then the object's vptr is stored */
void CConfigVar::OnceVtableGuard(uintptr_t flagAddress, uint8_t bit, uintptr_t objectAddress)
{
    uint8_t *const flags = reinterpret_cast<uint8_t *>(flagAddress);
    if ((*flags & bit) != 0) {
        return;
    }
    *flags = static_cast<uint8_t>(*flags | bit);
    reinterpret_cast<CConfigVar *>(objectAddress)->SetVtableOnly();
}

void CC_THISCALL S4R_CConfigVar_SetVtableOnly(CConfigVar *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

CConfigVar *CC_THISCALL S4R_CConfigVar_DeletingDestructor(CConfigVar *self, uint32_t flags)
{
    self->SetVtableOnly();
    if (flags & 1)
        operator delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* ------------------------------------------------------------------------ */
/* The value cell (+8) of the int and float variables (vtables 0x604E0C and 0x604E34)                       */
/* ------------------------------------------------------------------------ */

/* The value cell (+8) of the int and float variables */
static config::CConfigVarInt &IntVariable(CConfigVar *self) { return *static_cast<config::CConfigVarInt *>(self); }
static config::CConfigVarFloat &FloatVariable(CConfigVar *self) { return *static_cast<config::CConfigVarFloat *>(self); }

/* _ftol: 64 bits in edx:eax, 0x8000000000000000 for NaN and out-of-range values */
static int64_t TruncateLikeFtol(float value)
{
    if (value > -9.2233720368547758e18f && value < 9.2233720368547758e18f)
        return static_cast<int64_t>(value);
    return static_cast<int64_t>(0x8000000000000000LL);
}

namespace config {

/* 0x599730 (ret 4): fld dword ptr [esp+4]; ftol; mov [ecx+8], eax; the result stays in eax */
int32_t CConfigVarInt::SetFromFloat(float value)
{
    m_value = static_cast<int32_t>(TruncateLikeFtol(value));
    return m_value;
}

/* 0x599780: fld dword ptr [ecx+8]; jmp _ftol */
int32_t CConfigVarFloat::IntValue() { return static_cast<int32_t>(TruncateLikeFtol(m_value)); }

/* 0x5997B0 (ret 4): mov [ecx+8], dword argument; eax = the argument */
int32_t CConfigVarFloat::SetFromFloat(float value)
{
    m_value = value;
    return __builtin_bit_cast(int32_t, value);
}

}

/* 0x599700 (int variable, slot 0, ret 0): mov eax, [ecx+8] */
int32_t CC_THISCALL S4R_CConfigVarInt_GetCell(CConfigVar *self)
{
    const int32_t result = IntVariable(self).CConfigVarInt::IntValue();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x599710 (int variable, slot 1, ret 0): fild dword ptr [ecx+8] leaves the exact integer as a double on the x87 stack */
double CC_THISCALL S4R_CConfigVarInt_GetCellAsFloat(CConfigVar *self)
{
    return static_cast<double>(IntVariable(self).m_value);
}

/* 0x599730 (int variable, slot 7, ret 4) */
int32_t CC_THISCALL S4R_CConfigVarInt_SetCellFromFloat(CConfigVar *self, float v)
{
    const int32_t result = IntVariable(self).CConfigVarInt::SetFromFloat(v);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x599720 (int variable, slot 8, ret 4) and 0x5997B0 (float variable, slot 7, ret 4): the same code, a store of the dword */
int32_t CC_THISCALL S4R_CConfigVar_SetCellRaw(CConfigVar *self, int32_t v)
{
    const int32_t result = IntVariable(self).CConfigVarInt::SetValue(v);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x599780 (float variable, slot 0, ret 0; 64-bit result in edx:eax) */
int64_t CC_THISCALL S4R_CConfigVarFloat_GetCellAsInt(CConfigVar *self)
{
    return TruncateLikeFtol(FloatVariable(self).m_value);
}

/* 0x599790 (float variable, slot 1, ret 0): fld dword ptr [ecx+8]; ret */
float CC_THISCALL S4R_CConfigVarFloat_GetCell(CConfigVar *self)
{
    const float result = FloatVariable(self).CConfigVarFloat::FloatValue();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5997A0 (float variable, slot 8, ret 4): fild dword ptr [esp+4]; fstp dword ptr [ecx+8] (one rounding, as the cast) */
void CC_THISCALL S4R_CConfigVarFloat_SetCellFromInt(CConfigVar *self, int32_t v)
{
    FloatVariable(self).CConfigVarFloat::SetValue(v);
    S4R_NO_TAIL_JUMP();
}

/* The static initializers. Per variable the original has four little functions:
 *   thunk:  call init; jmp register          (called by the CRT before WinMain)
 *   init:   var.CStaticConfigVarInt(section, key, default)
 *   register: atexit(destroy)
 *   destroy:  if (!(guard & bit)) { guard |= bit; var.~CStaticConfigVarInt(); }   (the guard only keeps the one atexit
 *             call from running twice, so the rebuild has none)
 * Here one function replaces thunk, init and register, and a second one the destructor stub. */
namespace config {
struct ConfigVarDef {
    ConfigVariable variable;
    const char    *section;
    const char    *key;
    int            def;
};
}
using config::ConfigVarDef;
using config::ConfigVariable;
using config::ConfigVariables;

static const ConfigVarDef kConfigVars[] = {
#define CONFIG_VAR(n, thunk, bytes, name, section, key, def) {ConfigVariable::name, section, key, def},
#include "config/configvars.inc"
#undef CONFIG_VAR
};
extern const unsigned g_configVarCount;
const unsigned g_configVarCount = (unsigned)(sizeof kConfigVars / sizeof kConfigVars[0]);

static void ConfigVarDestroy(const ConfigVarDef *d)
{
    ConfigVariables::At(d->variable).~CStaticConfigVarInt();
}

int g_configVarsConstructed; /* diagnostics: how many of the initializers above ran */

static void ConfigVarInit(const ConfigVarDef *d, void (CC_CDECL *destroy)())
{
    g_configVarsConstructed++;
    new (&ConfigVariables::At(d->variable)) CStaticConfigVarInt(d->section, d->key, d->def);
    game_atexit(destroy);
}

#define CONFIG_VAR(n, thunk, bytes, name, section, key, def)                           \
    static void CC_CDECL ConfigVarDestroy_##n() { ConfigVarDestroy(&kConfigVars[n]); }        \
    void CC_CDECL S4R_ConfigVarInit_##n() { ConfigVarInit(&kConfigVars[n], ConfigVarDestroy_##n); }
#include "config/configvars.inc"
#include "msvc6_crt.h"


#undef CONFIG_VAR

/* thiscall thunk of 0x431180 (slot 2); the original does not use this (it is overwritten by its own code) */
msvc6::MsvcString *CC_THISCALL S4R_CConfigVar_DefaultString(CConfigVar *self, msvc6::MsvcString *out)
{
    msvc6::MsvcString *result = self->CConfigVar::StringValue(out);
    S4R_NO_TAIL_JUMP();
    return result;
}
