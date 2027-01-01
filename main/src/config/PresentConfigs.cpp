/*
 * PresentConfigs.cpp - the start-up initialisers of the eleven TStaticConfigIntArray globals of section "MAGIC" (see PresentConfigs.hpp)
 */
#include "msvc6.h"
#include "config/PresentConfigs.hpp"

namespace config {

/* the constructor of the TStaticConfigIntArray<7> instances (0x4B3040): the first int is stored at
 * +8, the last at +0x24. */
TStaticConfigIntArray<8> *PresentConfigs::Construct(void *object, const char *section, const char *key, const int32_t (&v)[8])
{
    return ::new (object) TStaticConfigIntArray<8>(section, key, v);
}

/* 0x4B3F40 (cdecl; no argument; plain ret; eax = the result of the constructor) */
TStaticConfigIntArray<8> *PresentConfigs::InitGoodsTrojan()
{
    const int32_t values[8] = {0x07, 0x20, 0x14, 0x0E, 0x22, 0x08, 0x19, 0x12};
    return Construct(&PresentGoodsTrojan(), "MAGIC", "PresentGoodsTrojan", values);
}

/* 0x4B3FA0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitChancesRoman()
{
    const int32_t values[8] = {0x7D, 0xFA, 0x177, 0x1F4, 0x271, 0x2EE, 0x36B, 0x3E8};
    return Construct(&PresentChancesRoman(), "MAGIC", "PresentChancesRoman", values);
}

/* 0x4B4010 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitChancesViking()
{
    const int32_t values[8] = {0x7D, 0xFA, 0x177, 0x1F4, 0x271, 0x2EE, 0x36B, 0x3E8};
    return Construct(&PresentChancesViking(), "MAGIC", "PresentChancesViking", values);
}

/* 0x4B4080 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitChancesMaya()
{
    const int32_t values[8] = {0x7D, 0xFA, 0x177, 0x1F4, 0x271, 0x2EE, 0x36B, 0x3E8};
    return Construct(&PresentChancesMaya(), "MAGIC", "PresentChancesMaya", values);
}

/* 0x4B40F0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitChancesDark()
{
    const int32_t values[8] = {0x7D, 0xFA, 0x177, 0x1F4, 0x271, 0x2EE, 0x36B, 0x3E8};
    return Construct(&PresentChancesDark(), "MAGIC", "PresentChancesDark", values);
}

/* 0x4B4160 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitChancesTrojan()
{
    const int32_t values[8] = {0x7D, 0xFA, 0x177, 0x1F4, 0x271, 0x2EE, 0x36B, 0x3E8};
    return Construct(&PresentChancesTrojan(), "MAGIC", "PresentChancesTrojan", values);
}

/* 0x4B41D0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitAmountsRoman()
{
    const int32_t values[8] = {8, 8, 6, 6, 4, 4, 4, 4};
    return Construct(&PresentAmountsRoman(), "MAGIC", "PresentAmountsRoman", values);
}

/* 0x4B4230 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitAmountsViking()
{
    const int32_t values[8] = {8, 8, 6, 6, 4, 4, 4, 4};
    return Construct(&PresentAmountsViking(), "MAGIC", "PresentAmountsViking", values);
}

/* 0x4B4290 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitAmountsMaya()
{
    const int32_t values[8] = {8, 8, 6, 6, 4, 4, 4, 4};
    return Construct(&PresentAmountsMaya(), "MAGIC", "PresentAmountsMaya", values);
}

/* 0x4B42F0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitAmountsDark()
{
    const int32_t values[8] = {8, 8, 6, 6, 4, 4, 4, 4};
    return Construct(&PresentAmountsDark(), "MAGIC", "PresentAmountsDark", values);
}

/* 0x4B4350 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitAmountsTrojan()
{
    const int32_t values[8] = {8, 8, 6, 6, 4, 4, 4, 4};
    return Construct(&PresentAmountsTrojan(), "MAGIC", "PresentAmountsTrojan", values);
}

/* 0x4B3DC0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitGoodsRoman()
{
    const int32_t values[8] = {0x07, 0x20, 0x14, 0x0E, 0x22, 0x08, 0x19, 0x12};
    return Construct(&PresentGoodsRoman(), "MAGIC", "PresentGoodsRoman", values);
}

/* 0x4B3E20 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitGoodsViking()
{
    const int32_t values[8] = {0x07, 0x20, 0x14, 0x0E, 0x22, 0x08, 0x19, 0x12};
    return Construct(&PresentGoodsViking(), "MAGIC", "PresentGoodsViking", values);
}

/* 0x4B3E80 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitGoodsMaya()
{
    const int32_t values[8] = {0x07, 0x20, 0x14, 0x0E, 0x22, 0x08, 0x19, 0x12};
    return Construct(&PresentGoodsMaya(), "MAGIC", "PresentGoodsMaya", values);
}

/* 0x4B3EE0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray<8> *PresentConfigs::InitGoodsDark()
{
    const int32_t values[8] = {0x07, 0x20, 0x14, 0x0E, 0x22, 0x08, 0x19, 0x12};
    return Construct(&PresentGoodsDark(), "MAGIC", "PresentGoodsDark", values);
}

} /* namespace config */

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitGoodsRoman(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitGoodsRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitGoodsViking(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitGoodsViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitGoodsMaya(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitGoodsMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitGoodsDark(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitGoodsDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitGoodsTrojan(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitGoodsTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitChancesRoman(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitChancesRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitChancesViking(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitChancesViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitChancesMaya(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitChancesMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitChancesDark(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitChancesDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitChancesTrojan(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitChancesTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitAmountsRoman(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitAmountsRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitAmountsViking(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitAmountsViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitAmountsMaya(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitAmountsMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitAmountsDark(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitAmountsDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitAmountsTrojan(void)
{
    config::TStaticConfigIntArray<8> *const result = config::PresentConfigs::InitAmountsTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}
