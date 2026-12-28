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
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "config/CConfigVar.hpp"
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
    m_vptr  = VTBL_ConfigVarBase;
    S4R_GetConfig()->Register(section, key, this);
}

/* 0x4498C0 */
CStaticConfigVarInt::CStaticConfigVarInt(const char *section, const char *key, int def)
    : CConfigVar(section, key, 1, 1)
{
    m_vptr  = VTBL_StaticConfigVarInt;
    m_value = def;
}

/* 0x449910 - the vtable of CConfigVar is set back (by the inlined base destructor) */
CStaticConfigVarInt::~CStaticConfigVarInt() { m_vptr = VTBL_ConfigVar; }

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
int32_t CC_THISCALL S4R_CConfigVar_ReturnZeroSlot0(CConfigVar *)
{
    return 0;
}

/* the float constant that slot 1 loads (fld dword ptr [0x5C5168]; the file holds 0.0) */
static const float *const kZeroFloat = reinterpret_cast<const float *>(EXE_ADDRESS(0x005C5168));

/* 0x431320 (slot 1): fld dword ptr [0x5C5168]; ret (a float return on the x87 stack) */
float CC_THISCALL S4R_CConfigVar_ReturnZeroFloatSlot1(CConfigVar *)
{
    return *kZeroFloat;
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

/* 0x50ED20: mov dword ptr [ecx], 0x5C5A40; ret (the base destructor body) */
void CConfigVar::DtorBody()
{
    m_vptr = VTBL_ConfigVar;
}

/* 0x431180 (slot 2): the default value of the variable is the empty string at 0x6829C4, so the original's copy of n bytes
 * (n = 0) and its grow and throw paths are not reached. Here: the out string is cleared, then tidied with keep = true
 * (MSVCP60 _Tidy, the import 0x5C153C), the same calls in the same order as the original. */
msvc6::MsvcString *CConfigVar::DefaultString(msvc6::MsvcString *out) const
{
    out->allocator = (uint8_t)(uintptr_t)out; /* quirk of the original kept: the low byte of the out pointer */
    out->ptr = 0;
    out->len = 0;
    out->res = 0;
    MSVCP60_Tidy(out, true);
    return out;
}

/* 0x431350 (slot 9): the scalar deleting destructor. The base body runs first; the object is deleted when bit 0 of flags is set. */
CConfigVar *CConfigVar::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        operator delete(this);
    return this;
}

void CC_THISCALL S4R_CConfigVar_DtorBody(CConfigVar *self)
{
    self->DtorBody();
}

/* 0x431300, 0x48B430, 0x4B30C0, 0x4F0970, 0x5996C0, 0x5996F0, 0x599770, 0x5997E0 and 0x599C90 (thiscall, ret 0): the base-part
   store of the vptr 0x5C5A40 and nothing else. */
void CConfigVar::SetVtableOnly()
{
    StoreVtable(this, VTBL_ConfigVar);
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
    CConfigVar *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* ------------------------------------------------------------------------ */
/* The value cell (+8) of the int and float variables (vtables 0x604E0C and 0x604E34)                       */
/* ------------------------------------------------------------------------ */

/* the cell as the int it is; CStaticConfigVarInt::m_value is the same 4 bytes */
static int32_t &ValueCell(CConfigVar *self)
{
    return reinterpret_cast<config::CStaticConfigVarInt *>(self)->m_value;
}

/* the cell read as a float (the bits are kept as the original's fld dword does) */
static float LoadFloatCell(CConfigVar *self)
{
    union { int32_t bits; float value; } cell;
    cell.bits = ValueCell(self);
    return cell.value;
}

/* 0x599700 (int variable, slot 0, ret 0): mov eax, [ecx+8] */
int32_t CC_THISCALL S4R_CConfigVarInt_GetCell(CConfigVar *self)
{
    return ValueCell(self);
}

/* 0x599710 (int variable, slot 1, ret 0): fild dword ptr [ecx+8] leaves the exact integer as a double on the x87 stack */
double CC_THISCALL S4R_CConfigVarInt_GetCellAsFloat(CConfigVar *self)
{
    return (double)ValueCell(self);
}

/* 0x599730 (int variable, slot 7, ret 4): fld dword ptr [esp+4]; ftol; mov [ecx+8], eax. _ftol returns 0x8000000000000000 for NaN
 * and out-of-range values, whose low dword is 0; the result (low dword) is also left in eax, the value the original returns. */
int32_t CC_THISCALL S4R_CConfigVarInt_SetCellFromFloat(CConfigVar *self, float v)
{
    int64_t truncated = 0x8000000000000000LL;
    if (v > -9.2233720368547758e18f && v < 9.2233720368547758e18f)
        truncated = (int64_t)v;
    ValueCell(self) = (int32_t)truncated;
    return ValueCell(self);
}

/* 0x599720 (int variable, slot 8, ret 4) and 0x5997B0 (float variable, slot 7, ret 4): mov [ecx+8], dword argument; eax = argument */
int32_t CC_THISCALL S4R_CConfigVar_SetCellRaw(CConfigVar *self, int32_t v)
{
    ValueCell(self) = v;
    return v;
}

/* 0x599780 (float variable, slot 0, ret 0): fld dword ptr [ecx+8]; jmp _ftol (truncation, 64-bit result in edx:eax) */
int64_t CC_THISCALL S4R_CConfigVarFloat_GetCellAsInt(CConfigVar *self)
{
    float v = LoadFloatCell(self);
    if (v > -9.2233720368547758e18f && v < 9.2233720368547758e18f)
        return (int64_t)v;
    return (int64_t)0x8000000000000000LL;
}

/* 0x599790 (float variable, slot 1, ret 0): fld dword ptr [ecx+8]; ret (the float on the x87 stack) */
float CC_THISCALL S4R_CConfigVarFloat_GetCell(CConfigVar *self)
{
    return LoadFloatCell(self);
}

/* 0x5997A0 (float variable, slot 8, ret 4): fild dword ptr [esp+4]; fstp dword ptr [ecx+8] (one rounding to float, as the cast) */
void CC_THISCALL S4R_CConfigVarFloat_SetCellFromInt(CConfigVar *self, int32_t v)
{
    union { int32_t bits; float value; } cell;
    cell.value = (float)v;
    ValueCell(self) = cell.bits;
}

/* The static initializers. Per variable the original has four little functions:
 *   thunk:  call init; jmp register          (called by the CRT before WinMain)
 *   init:   var.CStaticConfigVarInt(section, key, default)
 *   register: atexit(destroy)
 *   destroy:  if (!(guard & bit)) { guard |= bit; var.~CStaticConfigVarInt(); }
 * Here one function replaces thunk, init and register, and a second one the destructor stub. */
namespace config {
struct ConfigVarDef {
    uintptr_t   var; /* CStaticConfigVarInt in the game's data */
    const char *section;
    const char *key;
    int         def;
    uintptr_t   guard; /* uint8_t */
    uint8_t     bit;
};
}
using config::ConfigVarDef;

static const ConfigVarDef kConfigVars[] = {
#define CONFIG_VAR(n, thunk, bytes, var, section, key, def, guard, bit) {EXE_ADDRESS(var), section, key, def, EXE_ADDRESS(guard), bit},
#include "config/configvars.inc"
#undef CONFIG_VAR
};
extern const unsigned g_configVarCount;
const unsigned g_configVarCount = (unsigned)(sizeof kConfigVars / sizeof kConfigVars[0]);

static void ConfigVarDestroy(const ConfigVarDef *d)
{
    if (d->guard) {
        uint8_t *guard = (uint8_t *)d->guard;
        if (*guard & d->bit)
            return;
        *guard |= d->bit;
    }
    ((CStaticConfigVarInt *)d->var)->~CStaticConfigVarInt();
}

int g_configVarsConstructed; /* diagnostics: how many of the initializers above ran */

static void ConfigVarInit(const ConfigVarDef *d, void (CC_CDECL *destroy)())
{
    g_configVarsConstructed++;
    new ((void *)d->var) CStaticConfigVarInt(d->section, d->key, d->def);
    game_atexit(destroy);
}

#define CONFIG_VAR(n, thunk, bytes, var, section, key, def, guard, bit)                        \
    static void CC_CDECL ConfigVarDestroy_##n() { ConfigVarDestroy(&kConfigVars[n]); }        \
    void CC_CDECL S4R_ConfigVarInit_##n() { ConfigVarInit(&kConfigVars[n], ConfigVarDestroy_##n); }
#include "config/configvars.inc"
#include "msvc6_crt.h"


#undef CONFIG_VAR

/* thiscall thunk of 0x431180 (slot 2); the original does not use this (it is overwritten by its own code) */
msvc6::MsvcString *CC_THISCALL S4R_CConfigVar_DefaultString(CConfigVar *self, msvc6::MsvcString *out)
{
    msvc6::MsvcString *result = self->DefaultString(out);
    S4R_NO_TAIL_JUMP();
    return result;
}
