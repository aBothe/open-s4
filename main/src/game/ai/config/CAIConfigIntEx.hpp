/* game/ai/config/CAIConfigIntEx.hpp - CAIConfigIntEx (vtable 0x5F6F4C), an integer configuration variable of the AI derived from
   CConfigVar (the base vtable 0x5C5A40 is set back by the destructor). Only three of its slots are its own: slot 3 (0x5100A0) and
   slot 4 (0x510090) return the address of the value, slot 9 (0x50ED00) is the deleting destructor. Its other slots are the
   CConfigVar defaults (config/CConfigVar.cpp), the same as CAIConfigInt's.
   The layout is a guess from these functions: the vptr at +0, four CConfigVar flag bytes, the value at +8 (the address that slots 3
   and 4 return). The constructor 0x50EC90 is rebuilt as Construct (below); it writes +0x0C, +0x10 and +0x14 as well, so the object
   is 0x18 bytes. The registrars call the constructor through its address (CAIConfigIntEx.cpp), which reaches the hook.
   Namespace game::ai::config. */
#ifndef S4R_CAICONFIGINTEX_HPP
#define S4R_CAICONFIGINTEX_HPP

#include "msvc6.h"

#include "config/CConfigVar.hpp"

namespace game::ai::config {
class CAIConfigIntEx final : public ::config::CConfigVar {
public:
    /* the values as Construct resolves them; registers itself under section and key */
    CAIConfigIntEx(const char *section, const char *key, int32_t value, int32_t third, int32_t fourth)
        : ::config::CConfigVar(section, key, 2, 3), m_value(value), m_third(third), m_fourth(fourth), m_key(key) {}
    /* 0x5100A0 (slot 3) and 0x510090 (slot 4): the address of the three values */
    int32_t *ArrayStart() override { return &m_value; }
    int32_t *ArrayAddress() override { return &m_value; }
    /* slot 9 (0x50ED00) */
    ~CAIConfigIntEx() override {}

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

    int32_t     m_value;  /* +0x08: the value (its address is returned by slots 3 and 4) */
    int32_t     m_third;  /* +0x0C: the constructor's third value (set from the value when not given) */
    int32_t     m_fourth; /* +0x10: the constructor's fourth value (set from the third, then the value, when not given) */
    const char *m_key;    /* +0x14: the key argument of the constructor */

    /* 0x50EC90 (thiscall, four stack arguments: key, value, third, fourth; ret 0x10; returns this). 0x80000000 means "not given".
     * Calls the CConfigVar base constructor (0x599320) with the section and the key, then stores the values. */
    CAIConfigIntEx *Construct(const char *key, int32_t value, int32_t third, int32_t fourth);
public:
    /* the global objects of the registrations, each named after its key */
    static CAIConfigIntEx &AttackThresholdTotalVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806CF0 */
    static CAIConfigIntEx &SoldierLimitAbsoluteVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806CC0 */
    static CAIConfigIntEx &SoldierLimitRelativeVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806F10 */
    static CAIConfigIntEx &SpellMaskVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x805EC8 */
    static CAIConfigIntEx &DTExtraManaLimitVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806F70 */
    static CAIConfigIntEx &DTManakopterHallDelayVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806F58 */
    static CAIConfigIntEx &DTManakopterDelayVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806CA8 */
    static CAIConfigIntEx &AttackModeVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806F88 */
    static CAIConfigIntEx &AttackChancePartialVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806D88 */
    static CAIConfigIntEx &AttackThresholdPartialVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x805EE0 */
    static CAIConfigIntEx &AttackDelayVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806F28 */
    static CAIConfigIntEx &DTManakopterLimitVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806CD8 */
    static CAIConfigIntEx &DTAttackCheckDelayVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x805F10 */
    static CAIConfigIntEx &WarmachineModeVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806F40 */
    static CAIConfigIntEx &MagicModeVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806D58 */
    static CAIConfigIntEx &SpellFlagsVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x805F28 */
    static CAIConfigIntEx &DTManaPerSphereVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806D40 */
    static CAIConfigIntEx &DTMaxFarmsBaseVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806FA0 */
    static CAIConfigIntEx &DTMaxFarmsPerHourVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x805EF8 */
    static CAIConfigIntEx &DTExtraManaBaseAmountVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806FB8 */
    static CAIConfigIntEx &DTExtraManaAmountPerFarm2Var() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806D70 */
    static CAIConfigIntEx &DTExtraManaDelayVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806D28 */
    static CAIConfigIntEx &UsePioneersVar() { alignas(4) static uint8_t storage[0x18]{}; return reinterpret_cast<CAIConfigIntEx &>(storage); } /* 0x806D08 */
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
static_assert(offsetof(game::ai::config::CAIConfigIntEx, m_third) == 0x0C, "CAIConfigIntEx layout");
static_assert(offsetof(game::ai::config::CAIConfigIntEx, m_fourth) == 0x10, "CAIConfigIntEx layout");
static_assert(offsetof(game::ai::config::CAIConfigIntEx, m_key) == 0x14, "CAIConfigIntEx layout");
static_assert(sizeof(game::ai::config::CAIConfigIntEx) == 0x18, "CAIConfigIntEx layout");

/* hook entry points (the rebuilt code of CAIConfigIntEx.cpp; thiscall, with the stack arguments of each slot) */
int32_t *CC_THISCALL S4R_CAIConfigIntEx_ValueAddress(game::ai::config::CAIConfigIntEx *self);
game::ai::config::CAIConfigIntEx *CC_THISCALL S4R_CAIConfigIntEx_DeletingDestructor(game::ai::config::CAIConfigIntEx *self, int32_t flags);
/* 0x50EC90 (thiscall, four stack arguments: key, value, third, fourth; ret 0x10; returns this) */
game::ai::config::CAIConfigIntEx *CC_THISCALL S4R_CAIConfigIntEx_Construct(game::ai::config::CAIConfigIntEx *self, const char *key, int32_t value, int32_t third, int32_t fourth);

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
