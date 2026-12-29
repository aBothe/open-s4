/* config/CConfigVar.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CCONFIGVAR_HPP
#define S4R_CCONFIGVAR_HPP

#include "msvc6.h"

/* Configuration variables (BaseLib). The configuration manager keeps pointers to them and reads and writes them through the
 * virtuals of CConfigVar. The order of the virtuals is the slot order of the original vtable (0x5C5A40). CConfigManager.cpp */
namespace config {
class CConfigVar {               /* 8 bytes; RTTI ".?AVCConfigVar@@" */
public:
    /* selects the constructor that writes no field: for objects made without registering themselves (the values of a
     * configuration section) and to make an object a plain CConfigVar again */
    struct KeepFields {};
    explicit CConfigVar(KeepFields) {}
    CConfigVar(const char *section, const char *key, int a, int b); /* 0x599320: registers itself */

    /* slot 0 (0x431310): the value as an int */
    virtual int32_t IntValue() { return 0; }
    /* slot 1 (0x431320; x87 return): the value as a float */
    virtual float FloatValue() { return 0.0f; }
    /* slot 2 (0x431180; the hidden result string; ret 4): the value as a string; "" here */
    virtual msvc6::MsvcString *StringValue(msvc6::MsvcString *out);
    /* slot 3 (0x431260): the start of the number array, null for the scalar variables (GUESS: no caller found) */
    virtual int32_t *ArrayStart() { return nullptr; }
    /* slot 4 (0x431250): the address of the number array, null for the scalar variables */
    virtual int32_t *ArrayAddress() { return nullptr; }
    /* slot 5 (0x431280) */
    virtual void SetString(const msvc6::MsvcString *) {}
    /* slot 6 (0x431270) */
    virtual void SetText(const char *) {}
    /* slot 7 (0x431340): returns what the original leaves in eax */
    virtual int32_t SetFromFloat(float) { return 0; }
    /* slot 8 (0x431330) */
    virtual int32_t SetValue(int32_t) { return 0; }
    /* slot 9 (0x431350; a second copy at 0x599390) */
    virtual ~CConfigVar();

    /* 0x50ED20, 0x431300, 0x48B430, 0x4B30C0, 0x4F0970, 0x5996C0, 0x5996F0, 0x599770, 0x5997E0, 0x599C90: the object is a plain
     * CConfigVar from here on (the original stores its base vtable); no field changes */
    void SetVtableOnly();
    /* the once-guard of a static CConfigVar (0x431380, 0x4313E0, 0x431440, 0x4599B0, 0x459A10, 0x459A70, 0x459AD0, 0x46F640, 0x46F6A0,
     * 0x48B450): when bit is clear in the flag byte at flagAddress, the bit is set and SetVtableOnly runs on the object at objectAddress. */
    static void OnceVtableGuard(uintptr_t flagAddress, uint8_t bit, uintptr_t objectAddress);

    uint8_t     m_valid;         /* +4: set to 1 by the constructor */
    uint8_t     m_flag5, m_flag6; /* +5, +6: constructor arguments, both 1 for every variable of the game */
    uint8_t     m_flag7;         /* +7: 0 */
};
}
namespace config {
class CStaticConfigVarInt : public CConfigVar { /* 0xC bytes */
public:
    CStaticConfigVarInt(const char *section, const char *key, int def); /* 0x4498c0 */
    ~CStaticConfigVarInt() override;                                    /* 0x449910 */
    int32_t IntValue() override { return m_value; }                     /* 0x431290 */
    float FloatValue() override { return static_cast<float>(m_value); } /* 0x4312A0 */
    int32_t SetFromFloat(float value) override                          /* 0x4312C0 */
    {
        m_value = static_cast<int32_t>(value);
        return m_value;
    }
    int32_t SetValue(int32_t value) override                            /* 0x4312B0 */
    {
        m_value = value;
        return value;
    }
    int m_value;                 /* +8: what the game reads, e.g. g_cfgPlayIntro is ShowVideos.m_value */
};
}
config::CConfigVar *CC_THISCALL S4R_ConfigVarBase_ctor(config::CConfigVar *self, const char *section, const char *key, int a, int b);
config::CStaticConfigVarInt *CC_THISCALL S4R_ConfigVar_ctor(config::CStaticConfigVarInt *self, const char *section, const char *key, int def);
config::CStaticConfigVarInt *CC_THISCALL S4R_ConfigVar_DeletingDtor(config::CStaticConfigVarInt *self, int flags);
void CC_THISCALL S4R_ConfigVar_dtor(config::CStaticConfigVarInt *self);

/* The slots of CConfigVar's own vtable (0x5C5A40) that the derived vtables inherit: the defaults of every configuration variable.
 * Entry points of the hooks (thiscall, the stack arguments of each slot). */
int32_t CC_THISCALL S4R_CConfigVar_ReturnZeroSlot0(config::CConfigVar *self);   /* 0x431310 (slot 0, ret 0) */
float CC_THISCALL S4R_CConfigVar_ReturnZeroFloatSlot1(config::CConfigVar *self); /* 0x431320 (slot 1, ret 0; x87 return of 0.0) */
uint32_t CC_THISCALL S4R_CConfigVar_ReturnZeroSlot3(config::CConfigVar *self);  /* 0x431260 (slot 3, ret 0) */
uint32_t CC_THISCALL S4R_CConfigVar_ReturnZeroSlot4(config::CConfigVar *self);  /* 0x431250 (slot 4, ret 0) */
void CC_THISCALL S4R_CConfigVar_NoOpSlot5(config::CConfigVar *self, uint32_t arg); /* 0x431280 (slot 5, ret 4) */
void CC_THISCALL S4R_CConfigVar_NoOpSlot6(config::CConfigVar *self, uint32_t arg); /* 0x431270 (slot 6, ret 4) */
void CC_THISCALL S4R_CConfigVar_NoOpSlot7(config::CConfigVar *self, uint32_t arg); /* 0x431340 (slot 7, ret 4) */
void CC_THISCALL S4R_CConfigVar_NoOpSlot8(config::CConfigVar *self, uint32_t arg); /* 0x431330 (slot 8, ret 4) */
/* Hook thunks of the members above: the base destructor body (0x50ED20) and the deleting destructor (0x431350). */
void CC_THISCALL S4R_CConfigVar_DtorBody(config::CConfigVar *self);
/* hook thunk of CConfigVar::SetVtableOnly (nine sites, see the member) */
void CC_THISCALL S4R_CConfigVar_SetVtableOnly(config::CConfigVar *self);
/* hook thunk of CConfigVar::DefaultString (0x431180, slot 2) */
msvc6::MsvcString *CC_THISCALL S4R_CConfigVar_DefaultString(config::CConfigVar *self, msvc6::MsvcString *out);
config::CConfigVar *CC_THISCALL S4R_CConfigVar_DeletingDestructor(config::CConfigVar *self, uint32_t flags);
/* The 4-byte value cell at +8 of the two variable classes whose vptr is stored at 0x59598D (vtable 0x604E0C: int) and at 0x595A9D
 * (vtable 0x604E34: float). Both are 0xC bytes like CStaticConfigVarInt; the cell is the same memory as its m_value.
 * Slots of 0x604E0C: 0x599700 (slot 0), 0x599710 (slot 1), 0x599730 (slot 7), 0x599720 (slot 8). Slots of 0x604E34:
 * 0x599780 (slot 0), 0x599790 (slot 1), 0x5997B0 (slot 7), 0x5997A0 (slot 8). Thiscall; the stack arguments as the slot. */
int32_t CC_THISCALL S4R_CConfigVarInt_GetCell(config::CConfigVar *self);                          /* 0x599700: mov eax, [ecx+8]; ret */
double CC_THISCALL S4R_CConfigVarInt_GetCellAsFloat(config::CConfigVar *self);                    /* 0x599710: fild [ecx+8]; ret */
int32_t CC_THISCALL S4R_CConfigVarInt_SetCellFromFloat(config::CConfigVar *self, float v);        /* 0x599730: ftol(v) to +8; ret 4 */
int32_t CC_THISCALL S4R_CConfigVar_SetCellRaw(config::CConfigVar *self, int32_t v);               /* 0x599720, 0x5997B0: store dword; ret 4 */
int64_t CC_THISCALL S4R_CConfigVarFloat_GetCellAsInt(config::CConfigVar *self);                   /* 0x599780: fld [ecx+8]; jmp _ftol */
float CC_THISCALL S4R_CConfigVarFloat_GetCell(config::CConfigVar *self);                          /* 0x599790: fld [ecx+8]; ret */
void CC_THISCALL S4R_CConfigVarFloat_SetCellFromInt(config::CConfigVar *self, int32_t v);         /* 0x5997A0: fild v; fstp [ecx+8]; ret 4 */

#endif
