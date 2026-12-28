/**
 * @file CAIConfigIntEx.cpp
 * @brief CAIConfigIntEx (namespace game::ai::config): the second AI integer configuration variable (CAIConfigIntEx.hpp).
 */

/*
 * CAIConfigIntEx.cpp - the three slots of CAIConfigIntEx (vtable 0x5F6F4C) that are not CConfigVar defaults. The base destructor
 * body 0x50ED20 is called as the rebuilt CConfigVar body (config/CConfigVar.cpp).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "config/CConfigVar.hpp"
#include "game/ai/config/CAIConfigIntEx.hpp"

using game::ai::config::CAIConfigIntEx;

/* 0x5100A0 (slot 3) and 0x510090 (slot 4): lea eax, [ecx+8]; ret (no arguments, the address of the value) */
int32_t *CC_THISCALL S4R_CAIConfigIntEx_ValueAddress(CAIConfigIntEx *self)
{
    return &self->m_value;
}

/* 0x50ED00 (slot 9): scalar deleting destructor. push esi; mov esi, ecx; call 0x50ED20 (the base body stores the vtable 0x5C5A40);
 * delete when the flags argument has bit 0 (test byte [esp+8], 1; call 0x5AFEF6); returns the object. ret 4. */
CAIConfigIntEx *CC_THISCALL S4R_CAIConfigIntEx_DeletingDestructor(CAIConfigIntEx *self, int32_t flags)
{
    reinterpret_cast<config::CConfigVar *>(self)->DtorBody();
    if (flags & 1)
        operator delete(self);
    return self;
}

/* the registrations of the AI's defaults (CAIConfigIntEx.hpp). The constructor 0x50EC90 (thiscall: key, value, third and
   fourth as stack arguments; ret 0x10; eax = the object) is not rebuilt: it is called through its address. */
namespace {

using ConstructFn = game::ai::config::CAIConfigIntEx *(CC_THISCALL *)(game::ai::config::CAIConfigIntEx *, const char *, int32_t, int32_t, int32_t);

/* the value of an argument that is not given (0x80000000) */
constexpr int32_t kNotGiven = static_cast<int32_t>(0x80000000u);

game::ai::config::CAIConfigIntEx *ConstructAtOriginal(game::ai::config::CAIConfigIntEx *object, uintptr_t key, int32_t value, int32_t third, int32_t fourth)
{
    return reinterpret_cast<ConstructFn>(static_cast<uintptr_t>(EXE_ADDRESS(0x0050EC90u)))(object, reinterpret_cast<const char *>(key), value, third, fourth);
}

}

namespace {

/* The global objects of the registrations below, one accessor per Register function. Each name is the key of its registration:
 * taken from the function name (the key strings are not decoded here; the names of the keys in the comments are as written there). */
inline game::ai::config::CAIConfigIntEx &AttackThresholdTotalVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806CF0u)); }
inline game::ai::config::CAIConfigIntEx &SoldierLimitAbsoluteVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806CC0u)); }
inline game::ai::config::CAIConfigIntEx &SoldierLimitRelativeVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806F10u)); }
inline game::ai::config::CAIConfigIntEx &SpellMaskVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00805EC8u)); }
inline game::ai::config::CAIConfigIntEx &DTExtraManaLimitVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806F70u)); }
inline game::ai::config::CAIConfigIntEx &DTManakopterHallDelayVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806F58u)); }
inline game::ai::config::CAIConfigIntEx &DTManakopterDelayVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806CA8u)); }
inline game::ai::config::CAIConfigIntEx &AttackModeVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806F88u)); }
inline game::ai::config::CAIConfigIntEx &AttackChancePartialVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806D88u)); }
inline game::ai::config::CAIConfigIntEx &AttackThresholdPartialVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00805EE0u)); }
inline game::ai::config::CAIConfigIntEx &AttackDelayVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806F28u)); }
inline game::ai::config::CAIConfigIntEx &DTManakopterLimitVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806CD8u)); }
inline game::ai::config::CAIConfigIntEx &DTAttackCheckDelayVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00805F10u)); }
inline game::ai::config::CAIConfigIntEx &WarmachineModeVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806F40u)); }
inline game::ai::config::CAIConfigIntEx &MagicModeVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806D58u)); }
inline game::ai::config::CAIConfigIntEx &SpellFlagsVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00805F28u)); }
inline game::ai::config::CAIConfigIntEx &DTManaPerSphereVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806D40u)); }
inline game::ai::config::CAIConfigIntEx &DTMaxFarmsBaseVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806FA0u)); }
inline game::ai::config::CAIConfigIntEx &DTMaxFarmsPerHourVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00805EF8u)); }
inline game::ai::config::CAIConfigIntEx &DTExtraManaBaseAmountVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806FB8u)); }
inline game::ai::config::CAIConfigIntEx &DTExtraManaAmountPerFarm2Var() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806D70u)); }
inline game::ai::config::CAIConfigIntEx &DTExtraManaDelayVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806D28u)); }
inline game::ai::config::CAIConfigIntEx &UsePioneersVar() { return GAME_VAR(game::ai::config::CAIConfigIntEx, EXE_ADDRESS(0x00806D08u)); }

}

/* 0x0050EE50 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterAttackThresholdTotal()
{
    return ConstructAtOriginal(&AttackThresholdTotalVar(), EXE_ADDRESS(0x0065F610u), 0xE1, kNotGiven, kNotGiven);
}

/* 0x0050EEA0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterSoldierLimitAbsolute()
{
    return ConstructAtOriginal(&SoldierLimitAbsoluteVar(), EXE_ADDRESS(0x0065F628u), 0xFA, 0x1F4, 0);
}

/* 0x0050EEF0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterSoldierLimitRelative()
{
    return ConstructAtOriginal(&SoldierLimitRelativeVar(), EXE_ADDRESS(0x0065F640u), 0xC8, 0xFA, 0);
}

/* 0x0050EFE0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterSpellMask()
{
    return ConstructAtOriginal(&SpellMaskVar(), EXE_ADDRESS(0x0065F674u), 0x7F, 0xFF, 0xFF);
}

/* 0x0050F260 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTExtraManaLimit()
{
    return ConstructAtOriginal(&DTExtraManaLimitVar(), EXE_ADDRESS(0x0065F708u), 0x64, 0xC8, 0);
}

/* 0x0050F300 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTManakopterHallDelay()
{
    return ConstructAtOriginal(&DTManakopterHallDelayVar(), EXE_ADDRESS(0x0065F728u), 0xF0, 0x78, 0x3C);
}

/* 0x0050F350 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTManakopterDelay()
{
    return ConstructAtOriginal(&DTManakopterDelayVar(), EXE_ADDRESS(0x0065F740u), 0x258, 0x12C, 0x96);
}

/* 0x0050EC70 (cdecl; ret 0; eax = the object): the registration of "AttackMode" (value 2; the object at 0x00806F88) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterAttackMode()
{
    return ConstructAtOriginal(&AttackModeVar(), EXE_ADDRESS(0x0065F54Cu), 2, kNotGiven, kNotGiven);
}

/* 0x0050EDB0 (cdecl; ret 0; eax = the object): the registration of "AttackChancePartial" (value 0x14; the object at 0x00806D88) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterAttackChancePartial()
{
    return ConstructAtOriginal(&AttackChancePartialVar(), EXE_ADDRESS(0x0065F5E4u), 0x14, kNotGiven, kNotGiven);
}

/* 0x0050EE00 (cdecl; ret 0; eax = the object): the registration of "AttackThresholdPartial" (value 0xAF; the object at 0x00805EE0) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterAttackThresholdPartial()
{
    return ConstructAtOriginal(&AttackThresholdPartialVar(), EXE_ADDRESS(0x0065F5F8u), 0xAF, kNotGiven, kNotGiven);
}

/* 0x0050ED60 (cdecl; ret 0; eax = the object): the registration of "AttackDelay" (value 0x4B, third 0x2D, fourth 0x1E; the object at 0x00806F28) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterAttackDelay()
{
    return ConstructAtOriginal(&AttackDelayVar(), EXE_ADDRESS(0x0065F5D8u), 0x4B, 0x2D, 0x1E);
}

/* 0x0050F3A0 (cdecl; ret 0; eax = the object): the registration of "DTManakopterLimit" (value 1, third 1, fourth 1; the object at 0x00806CD8) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTManakopterLimit()
{
    return ConstructAtOriginal(&DTManakopterLimitVar(), EXE_ADDRESS(0x0065F754u), 1, 1, 1);
}

/* 0x0050F3F0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTAttackCheckDelay()
{
    return ConstructAtOriginal(&DTAttackCheckDelayVar(), EXE_ADDRESS(0x0065F768u), 0xA, 5, 1);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTAttackCheckDelay()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTAttackCheckDelay();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterAttackThresholdTotal()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterAttackThresholdTotal();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterSoldierLimitAbsolute()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterSoldierLimitAbsolute();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterSoldierLimitRelative()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterSoldierLimitRelative();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterSpellMask()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterSpellMask();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTExtraManaLimit()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTExtraManaLimit();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTManakopterHallDelay()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTManakopterHallDelay();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTManakopterDelay()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTManakopterDelay();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterAttackMode()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterAttackMode();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterAttackChancePartial()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterAttackChancePartial();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterAttackThresholdPartial()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterAttackThresholdPartial();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterAttackDelay()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterAttackDelay();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTManakopterLimit()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTManakopterLimit();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50EF40 (cdecl; ret; eax = the object): the registration of "WarmachineMode" at the global 0x00806F40 */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterWarmachineMode()
{
    return ConstructAtOriginal(&WarmachineModeVar(), EXE_ADDRESS(0x0065F658u), 0x0, 0x0, 0x0);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterWarmachineMode()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterWarmachineMode();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50EF90 (cdecl; ret; eax = the object): the registration of "MagicMode" at the global 0x00806D58 */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterMagicMode()
{
    return ConstructAtOriginal(&MagicModeVar(), EXE_ADDRESS(0x0065F668u), 0x0, 0x0, 0x0);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterMagicMode()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterMagicMode();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50F030 (cdecl; ret; eax = the object): the registration of "SpellFlags" at the global 0x00805F28 */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterSpellFlags()
{
    return ConstructAtOriginal(&SpellFlagsVar(), EXE_ADDRESS(0x0065F680u), 0x0, 0x0, 0x0);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterSpellFlags()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterSpellFlags();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50F080 (cdecl; ret; eax = the object): the registration of "DTManaPerSphere" at the global 0x00806D40 */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTManaPerSphere()
{
    return ConstructAtOriginal(&DTManaPerSphereVar(), EXE_ADDRESS(0x0065F68Cu), 0x2, 0x6, 0x8);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTManaPerSphere()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTManaPerSphere();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50F0D0 (cdecl; ret; eax = the object): the registration of "DTMaxFarmsBase" at the global 0x00806FA0 */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTMaxFarmsBase()
{
    return ConstructAtOriginal(&DTMaxFarmsBaseVar(), EXE_ADDRESS(0x0065F69Cu), 0x3, 0x5, 0x0);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTMaxFarmsBase()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTMaxFarmsBase();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50F120 (cdecl; ret; eax = the object): the registration of "DTMaxFarmsPerHour" at the global 0x00805EF8 */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTMaxFarmsPerHour()
{
    return ConstructAtOriginal(&DTMaxFarmsPerHourVar(), EXE_ADDRESS(0x0065F6ACu), 0xC, 0xF, 0x0);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTMaxFarmsPerHour()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTMaxFarmsPerHour();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50F170 (cdecl; ret; eax = the object): the registration of "DTExtraManaBaseAmount" at the global 0x00806FB8 */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTExtraManaBaseAmount()
{
    return ConstructAtOriginal(&DTExtraManaBaseAmountVar(), EXE_ADDRESS(0x0065F6C0u), 0x1, 0x2, 0x3);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTExtraManaBaseAmount()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTExtraManaBaseAmount();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50F1C0 (cdecl; ret; eax = the object): the registration of "DTExtraManaAmountPerFarm2" at the global 0x00806D70 */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTExtraManaAmountPerFarm2()
{
    return ConstructAtOriginal(&DTExtraManaAmountPerFarm2Var(), EXE_ADDRESS(0x0065F6D8u), 0x1, 0x2, 0x3);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTExtraManaAmountPerFarm2()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTExtraManaAmountPerFarm2();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50F210 (cdecl; ret; eax = the object): the registration of "DTExtraManaDelay" at the global 0x00806D28 */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTExtraManaDelay()
{
    return ConstructAtOriginal(&DTExtraManaDelayVar(), EXE_ADDRESS(0x0065F6F4u), 0x3C, 0x3C, 0x3C);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterDTExtraManaDelay()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterDTExtraManaDelay();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50F2B0 (cdecl; ret; eax = the object): the registration of "UsePioneers" at the global 0x00806D08 */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterUsePioneers()
{
    return ConstructAtOriginal(&UsePioneersVar(), EXE_ADDRESS(0x0065F71Cu), 0x1, 0x2, 0x2);
}

game::ai::config::CAIConfigIntEx *CC_CDECL S4R_CAIConfigIntEx_RegisterUsePioneers()
{
    game::ai::config::CAIConfigIntEx *const result = game::ai::config::CAIConfigIntEx::RegisterUsePioneers();
    S4R_NO_TAIL_JUMP();
    return result;
}
