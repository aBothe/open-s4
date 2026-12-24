/**
 * @file CAIConfigIntEx.cpp
 * @brief CAIConfigIntEx (namespace game::ai::config): the second AI integer configuration variable (CAIConfigIntEx.hpp).
 */

/*
 * CAIConfigIntEx.cpp - the three slots of CAIConfigIntEx (vtable 0x5F6F4C) that are not CConfigVar defaults. The base destructor
 * body 0x50ED20 is called as the rebuilt CConfigVar body (config/CConfigVar.cpp).
 */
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

game::ai::config::CAIConfigIntEx *Construct(game::ai::config::CAIConfigIntEx *object, uintptr_t key, int32_t value, int32_t third, int32_t fourth)
{
    return reinterpret_cast<ConstructFn>(static_cast<uintptr_t>(0x0050EC90u))(object, reinterpret_cast<const char *>(key), value, third, fourth);
}

}

/* 0x0050EE50 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterAttackThresholdTotal()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00806CF0u), 0x0065F610u, 0xE1, kNotGiven, kNotGiven);
}

/* 0x0050EEA0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterSoldierLimitAbsolute()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00806CC0u), 0x0065F628u, 0xFA, 0x1F4, 0);
}

/* 0x0050EEF0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterSoldierLimitRelative()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00806F10u), 0x0065F640u, 0xC8, 0xFA, 0);
}

/* 0x0050EFE0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterSpellMask()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00805EC8u), 0x0065F674u, 0x7F, 0xFF, 0xFF);
}

/* 0x0050F260 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTExtraManaLimit()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00806F70u), 0x0065F708u, 0x64, 0xC8, 0);
}

/* 0x0050F300 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTManakopterHallDelay()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00806F58u), 0x0065F728u, 0xF0, 0x78, 0x3C);
}

/* 0x0050F350 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTManakopterDelay()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00806CA8u), 0x0065F740u, 0x258, 0x12C, 0x96);
}

/* 0x0050EC70 (cdecl; ret 0; eax = the object): the registration of "AttackMode" (value 2; the object at 0x00806F88) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterAttackMode()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00806F88u), 0x0065F54Cu, 2, kNotGiven, kNotGiven);
}

/* 0x0050EDB0 (cdecl; ret 0; eax = the object): the registration of "AttackChancePartial" (value 0x14; the object at 0x00806D88) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterAttackChancePartial()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00806D88u), 0x0065F5E4u, 0x14, kNotGiven, kNotGiven);
}

/* 0x0050EE00 (cdecl; ret 0; eax = the object): the registration of "AttackThresholdPartial" (value 0xAF; the object at 0x00805EE0) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterAttackThresholdPartial()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00805EE0u), 0x0065F5F8u, 0xAF, kNotGiven, kNotGiven);
}

/* 0x0050ED60 (cdecl; ret 0; eax = the object): the registration of "AttackDelay" (value 0x4B, third 0x2D, fourth 0x1E; the object at 0x00806F28) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterAttackDelay()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00806F28u), 0x0065F5D8u, 0x4B, 0x2D, 0x1E);
}

/* 0x0050F3A0 (cdecl; ret 0; eax = the object): the registration of "DTManakopterLimit" (value 1, third 1, fourth 1; the object at 0x00806CD8) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTManakopterLimit()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00806CD8u), 0x0065F754u, 1, 1, 1);
}

/* 0x0050F3F0 (cdecl; ret 0; eax = the object) */
game::ai::config::CAIConfigIntEx *game::ai::config::CAIConfigIntEx::RegisterDTAttackCheckDelay()
{
    return Construct(&GAME_VAR(game::ai::config::CAIConfigIntEx, 0x00805F10u), 0x0065F768u, 0xA, 5, 1);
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
