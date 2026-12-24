/*
 * PresentConfigs.cpp - the start-up initialisers of the eleven TStaticConfigIntArray globals of section "MAGIC" (see PresentConfigs.hpp)
 */
#include "s4.h"
#include "config/PresentConfigs.hpp"

namespace config {

/* 0x4B3040 (thiscall; ten stack arguments: section, key, eight ints; ret 0x28; returns this): the constructor of the
 * TStaticConfigIntArray<7> instances. The first int is stored at +8, the last at +0x24. */
TStaticConfigIntArray *PresentConfigs::Construct(void *object, const char *section, const char *key, const int32_t (&v)[8])
{
    return ((TStaticConfigIntArray *(CC_THISCALL *)(void *, const char *, const char *, int32_t, int32_t, int32_t, int32_t, int32_t,
                                                   int32_t, int32_t, int32_t))0x004B3040u)(object, section, key, v[0], v[1], v[2], v[3],
                                                                                          v[4], v[5], v[6], v[7]);
}

/* 0x4B3F40 (cdecl; no argument; plain ret; eax = the result of the constructor) */
TStaticConfigIntArray *PresentConfigs::InitGoodsTrojan()
{
    const int32_t values[8] = {0x07, 0x20, 0x14, 0x0E, 0x22, 0x08, 0x19, 0x12};
    return Construct(reinterpret_cast<void *>(0x007953D0u), "MAGIC", "PresentGoodsTrojan", values);
}

/* 0x4B3FA0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitChancesRoman()
{
    const int32_t values[8] = {0x7D, 0xFA, 0x177, 0x1F4, 0x271, 0x2EE, 0x36B, 0x3E8};
    return Construct(reinterpret_cast<void *>(0x00795870u), "MAGIC", "PresentChancesRoman", values);
}

/* 0x4B4010 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitChancesViking()
{
    const int32_t values[8] = {0x7D, 0xFA, 0x177, 0x1F4, 0x271, 0x2EE, 0x36B, 0x3E8};
    return Construct(reinterpret_cast<void *>(0x00794F60u), "MAGIC", "PresentChancesViking", values);
}

/* 0x4B4080 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitChancesMaya()
{
    const int32_t values[8] = {0x7D, 0xFA, 0x177, 0x1F4, 0x271, 0x2EE, 0x36B, 0x3E8};
    return Construct(reinterpret_cast<void *>(0x00794FD8u), "MAGIC", "PresentChancesMaya", values);
}

/* 0x4B40F0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitChancesDark()
{
    const int32_t values[8] = {0x7D, 0xFA, 0x177, 0x1F4, 0x271, 0x2EE, 0x36B, 0x3E8};
    return Construct(reinterpret_cast<void *>(0x00795468u), "MAGIC", "PresentChancesDark", values);
}

/* 0x4B4160 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitChancesTrojan()
{
    const int32_t values[8] = {0x7D, 0xFA, 0x177, 0x1F4, 0x271, 0x2EE, 0x36B, 0x3E8};
    return Construct(reinterpret_cast<void *>(0x007954B8u), "MAGIC", "PresentChancesTrojan", values);
}

/* 0x4B41D0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitAmountsRoman()
{
    const int32_t values[8] = {8, 8, 6, 6, 4, 4, 4, 4};
    return Construct(reinterpret_cast<void *>(0x00795168u), "MAGIC", "PresentAmountsRoman", values);
}

/* 0x4B4230 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitAmountsViking()
{
    const int32_t values[8] = {8, 8, 6, 6, 4, 4, 4, 4};
    return Construct(reinterpret_cast<void *>(0x007957D8u), "MAGIC", "PresentAmountsViking", values);
}

/* 0x4B4290 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitAmountsMaya()
{
    const int32_t values[8] = {8, 8, 6, 6, 4, 4, 4, 4};
    return Construct(reinterpret_cast<void *>(0x00795430u), "MAGIC", "PresentAmountsMaya", values);
}

/* 0x4B42F0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitAmountsDark()
{
    const int32_t values[8] = {8, 8, 6, 6, 4, 4, 4, 4};
    return Construct(reinterpret_cast<void *>(0x00795800u), "MAGIC", "PresentAmountsDark", values);
}

/* 0x4B4350 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitAmountsTrojan()
{
    const int32_t values[8] = {8, 8, 6, 6, 4, 4, 4, 4};
    return Construct(reinterpret_cast<void *>(0x00795378u), "MAGIC", "PresentAmountsTrojan", values);
}

/* 0x4B3DC0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitGoodsRoman()
{
    const int32_t values[8] = {0x07, 0x20, 0x14, 0x0E, 0x22, 0x08, 0x19, 0x12};
    return Construct(reinterpret_cast<void *>(0x007958D0u), "MAGIC", "PresentGoodsRoman", values);
}

/* 0x4B3E20 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitGoodsViking()
{
    const int32_t values[8] = {0x07, 0x20, 0x14, 0x0E, 0x22, 0x08, 0x19, 0x12};
    return Construct(reinterpret_cast<void *>(0x00795898u), "MAGIC", "PresentGoodsViking", values);
}

/* 0x4B3E80 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitGoodsMaya()
{
    const int32_t values[8] = {0x07, 0x20, 0x14, 0x0E, 0x22, 0x08, 0x19, 0x12};
    return Construct(reinterpret_cast<void *>(0x00795298u), "MAGIC", "PresentGoodsMaya", values);
}

/* 0x4B3EE0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *PresentConfigs::InitGoodsDark()
{
    const int32_t values[8] = {0x07, 0x20, 0x14, 0x0E, 0x22, 0x08, 0x19, 0x12};
    return Construct(reinterpret_cast<void *>(0x007951C0u), "MAGIC", "PresentGoodsDark", values);
}

} /* namespace config */

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitGoodsRoman(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitGoodsRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitGoodsViking(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitGoodsViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitGoodsMaya(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitGoodsMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitGoodsDark(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitGoodsDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitGoodsTrojan(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitGoodsTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitChancesRoman(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitChancesRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitChancesViking(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitChancesViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitChancesMaya(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitChancesMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitChancesDark(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitChancesDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitChancesTrojan(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitChancesTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitAmountsRoman(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitAmountsRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitAmountsViking(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitAmountsViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitAmountsMaya(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitAmountsMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitAmountsDark(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitAmountsDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitAmountsTrojan(void)
{
    config::TStaticConfigIntArray *const result = config::PresentConfigs::InitAmountsTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}
