/* game/ai/config/CAIConfigIntEx.hpp - CAIConfigIntEx (vtable 0x5F6F4C), an integer configuration variable of the AI derived from
   CConfigVar (the base vtable 0x5C5A40 is set back by the destructor). Only three of its slots are its own: slot 3 (0x5100A0) and
   slot 4 (0x510090) return the address of the value, slot 9 (0x50ED00) is the deleting destructor. Its other slots are the
   CConfigVar defaults (config/CConfigVar.cpp), the same as CAIConfigInt's.
   The layout is a guess from these functions: the vptr at +0, four CConfigVar flag bytes, the value at +8 (the address that slots 3
   and 4 return). The constructor is 0x50EC90 (thiscall: key, value, third and fourth as stack arguments; ret 0x10). It writes +0x0C, +0x10 and
   +0x14 as well, so the object is at least 0x18 bytes; the static_assert of the size (0x0C) is therefore too small. The constructor
   is not rebuilt: the registrars call it through its address (CAIConfigIntEx.cpp).
   Namespace game::ai::config. */
#ifndef S4R_CAICONFIGINTEX_HPP
#define S4R_CAICONFIGINTEX_HPP

#include "msvc6.h"

namespace game::ai::config {
class CAIConfigIntEx {
public:
    int32_t *ValueAddress();                              /* 0x5100A0 (slot 3) and 0x510090 (slot 4): lea eax, [ecx+8]; ret */
    CAIConfigIntEx *DeletingDestructor(int32_t flags);    /* 0x50ED00 (slot 9): ret 4 */
    /* 0x0050EE50 (cdecl, no arguments; ret 0; eax = the object): the default of the global at 0x00806CF0u */
    static game::ai::config::CAIConfigIntEx *RegisterAttackThresholdTotal();
    /* 0x0050EEA0 (cdecl, no arguments; ret 0; eax = the object): the default of the global at 0x00806CC0u */
    static game::ai::config::CAIConfigIntEx *RegisterSoldierLimitAbsolute();
    /* 0x0050EEF0 (cdecl, no arguments; ret 0; eax = the object): the default of the global at 0x00806F10u */
    static game::ai::config::CAIConfigIntEx *RegisterSoldierLimitRelative();
    /* 0x0050EFE0 (cdecl, no arguments; ret 0; eax = the object): the default of the global at 0x00805EC8u */
    static game::ai::config::CAIConfigIntEx *RegisterSpellMask();
    /* 0x0050F260 (cdecl, no arguments; ret 0; eax = the object): the default of the global at 0x00806F70u */
    static game::ai::config::CAIConfigIntEx *RegisterDTExtraManaLimit();
    /* 0x0050F300 (cdecl, no arguments; ret 0; eax = the object): the default of the global at 0x00806F58u */
    static game::ai::config::CAIConfigIntEx *RegisterDTManakopterHallDelay();
    /* 0x0050F350 (cdecl, no arguments; ret 0; eax = the object): the default of the global at 0x00806CA8u */
    static game::ai::config::CAIConfigIntEx *RegisterDTManakopterDelay();
    /* 0x0050EC70 (cdecl, no arguments; ret 0; eax = the object): the registration of "AttackMode" at the global 0x00806F88u */
    static game::ai::config::CAIConfigIntEx *RegisterAttackMode();
    /* 0x0050EDB0 (cdecl, no arguments; ret 0; eax = the object): the registration of "AttackChancePartial" at 0x00806D88u */
    static game::ai::config::CAIConfigIntEx *RegisterAttackChancePartial();
    /* 0x0050EE00 (cdecl, no arguments; ret 0; eax = the object): the registration of "AttackThresholdPartial" at 0x00805EE0u */
    static game::ai::config::CAIConfigIntEx *RegisterAttackThresholdPartial();
    /* 0x0050F3F0 (cdecl, no arguments; ret 0; eax = the object): the registration of "DTAttackCheckDelay" (value 0xA, third 5,
       fourth 1) at the global 0x00805F10u */
    static game::ai::config::CAIConfigIntEx *RegisterDTAttackCheckDelay();
    /* 0x0050ED60 (cdecl, no arguments; ret 0; eax = the object): the registration of "AttackDelay" at the global 0x00806F28u */
    static game::ai::config::CAIConfigIntEx *RegisterAttackDelay();
    /* 0x0050F3A0 (cdecl, no arguments; ret 0; eax = the object): the registration of "DTManakopterLimit" at 0x00806CD8u */
    static game::ai::config::CAIConfigIntEx *RegisterDTManakopterLimit();

    const void *m_vptr;   /* +0x00: the vtable 0x5F6F4C (set by the constructor, not read) */
    uint8_t     m_flags[4]; /* +0x04: the CConfigVar flag bytes (not read yet) */
    int32_t     m_value;  /* +0x08: the value (its address is returned by slots 3 and 4) */
public:
    /* static registrations: each constructs one global with its key and values */
    static game::ai::config::CAIConfigIntEx *RegisterWarmachineMode();   /* 0x50EF40 (cdecl; global 0x00806F40) */
    static game::ai::config::CAIConfigIntEx *RegisterMagicMode();   /* 0x50EF90 (cdecl; global 0x00806D58) */
    static game::ai::config::CAIConfigIntEx *RegisterSpellFlags();   /* 0x50F030 (cdecl; global 0x00805F28) */
    static game::ai::config::CAIConfigIntEx *RegisterDTManaPerSphere();   /* 0x50F080 (cdecl; global 0x00806D40) */
    static game::ai::config::CAIConfigIntEx *RegisterDTMaxFarmsBase();   /* 0x50F0D0 (cdecl; global 0x00806FA0) */
    static game::ai::config::CAIConfigIntEx *RegisterDTMaxFarmsPerHour();   /* 0x50F120 (cdecl; global 0x00805EF8) */
    static game::ai::config::CAIConfigIntEx *RegisterDTExtraManaBaseAmount();   /* 0x50F170 (cdecl; global 0x00806FB8) */
    static game::ai::config::CAIConfigIntEx *RegisterDTExtraManaAmountPerFarm2();   /* 0x50F1C0 (cdecl; global 0x00806D70) */
    static game::ai::config::CAIConfigIntEx *RegisterDTExtraManaDelay();   /* 0x50F210 (cdecl; global 0x00806D28) */
    static game::ai::config::CAIConfigIntEx *RegisterUsePioneers();   /* 0x50F2B0 (cdecl; global 0x00806D08) */
};
}

static_assert(offsetof(game::ai::config::CAIConfigIntEx, m_value) == 0x08, "CAIConfigIntEx layout");
static_assert(sizeof(game::ai::config::CAIConfigIntEx) == 0x0C, "CAIConfigIntEx layout");

/* hook entry points (the rebuilt code of CAIConfigIntEx.cpp; thiscall, with the stack arguments of each slot) */
int32_t *CC_THISCALL S4R_CAIConfigIntEx_ValueAddress(game::ai::config::CAIConfigIntEx *self);
game::ai::config::CAIConfigIntEx *CC_THISCALL S4R_CAIConfigIntEx_DeletingDestructor(game::ai::config::CAIConfigIntEx *self, int32_t flags);

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterAttackThresholdTotal(); /* 0x0050EE50 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterSoldierLimitAbsolute(); /* 0x0050EEA0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterSoldierLimitRelative(); /* 0x0050EEF0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterSpellMask(); /* 0x0050EFE0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTExtraManaLimit(); /* 0x0050F260 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTManakopterHallDelay(); /* 0x0050F300 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTManakopterDelay(); /* 0x0050F350 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterAttackMode(); /* 0x0050EC70 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterAttackChancePartial(); /* 0x0050EDB0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterAttackThresholdPartial(); /* 0x0050EE00 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTAttackCheckDelay(); /* 0x0050F3F0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterAttackDelay(); /* 0x0050ED60 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTManakopterLimit(); /* 0x0050F3A0 (cdecl; ret 0; eax = the object) */

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterWarmachineMode();   /* 0x50EF40 */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterMagicMode();   /* 0x50EF90 */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterSpellFlags();   /* 0x50F030 */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTManaPerSphere();   /* 0x50F080 */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTMaxFarmsBase();   /* 0x50F0D0 */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTMaxFarmsPerHour();   /* 0x50F120 */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTExtraManaBaseAmount();   /* 0x50F170 */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTExtraManaAmountPerFarm2();   /* 0x50F1C0 */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTExtraManaDelay();   /* 0x50F210 */
game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterUsePioneers();   /* 0x50F2B0 */

#endif
