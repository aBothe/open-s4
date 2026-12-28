/*
 * SpellConfigs.cpp - the start-up initialisers of the twenty-one TStaticConfigIntArray globals of section "MAGIC" (see SpellConfigs.hpp)
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "config/PresentConfigs.hpp"
#include "config/SpellConfigs.hpp"

namespace config {

/* 0x4B3220 (cdecl; plain ret; eax = the result of the constructor 0x4B3040) */
TStaticConfigIntArray *SpellConfigs::InitEffectsMaya()
{
    const int32_t values[8] = {0x18, 0x1B, 0x25, 0x1E, 0x26, 0x28, 0x29, 0x2F};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795530u)), "MAGIC", "SpellEffectsMaya", values);
}

/* 0x4B3280 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitSoundEffectsMaya()
{
    const int32_t values[8] = {0x41, 0x43, 0x42, 0x40, 0x00, 0x54, 0x51, 0x47};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007954E0u)), "MAGIC", "SpellSoundEffectsMaya", values);
}

/* 0x4B32E0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitEffectsDark()
{
    const int32_t values[8] = {0x00, 0x00, 0x65, 0x00, 0x00, 0x00, 0x00, 0x66};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795108u)), "MAGIC", "SpellEffectsDark", values);
}

/* 0x4B3340 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitSoundEffectsDark()
{
    const int32_t values[8] = {0x41, 0x43, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795080u)), "MAGIC", "SpellSoundEffectsDark", values);
}

/* 0x4B33A0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitEffectsTrojan()
{
    const int32_t values[8] = {0x18, 0x1B, 0x00, 0x1E, 0x00, 0x6C, 0x69, 0x67};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795568u)), "MAGIC", "SpellEffectsTrojan", values);
}

/* 0x4B3400 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitSoundEffectsTrojan()
{
    const int32_t values[8] = {0x41, 0x39, 0x3B, 0x61, 0x62, 0x39, 0x38, 0x3A};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795350u)), "MAGIC", "SpellSoundEffectsTrojan", values);
}

/* 0x4B3460 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitCostsRoman()
{
    const int32_t values[8] = {0x0A, 0x14, 0x0F, 0x1E, 0x14, 0x28, 0x14, 0x1E};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795508u)), "MAGIC", "SpellCostsRoman", values);
}

/* 0x4B34C0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitCostsViking()
{
    const int32_t values[8] = {0x0A, 0x14, 0x1E, 0x1E, 0x14, 0x28, 0x14, 0x28};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007955E8u)), "MAGIC", "SpellCostsViking", values);
}

/* 0x4B3520 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitCostsMaya()
{
    const int32_t values[8] = {0x0A, 0x14, 0x1E, 0x1E, 0x14, 0x28, 0x14, 0x28};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007958F8u)), "MAGIC", "SpellCostsMaya", values);
}

/* 0x4B3580 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitCostsDark()
{
    const int32_t values[8] = {0x0A, 0x14, 0x1E, 0x1E, 0x14, 0x28, 0x14, 0x28};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795220u)), "MAGIC", "SpellCostsDark", values);
}

/* 0x4B35E0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitCostsTrojan()
{
    const int32_t values[8] = {0x0A, 0x14, 0x1E, 0x1E, 0x14, 0x28, 0x14, 0x28};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007950D0u)), "MAGIC", "SpellCostsTrojan", values);
}

/* 0x4B3640 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitRadiiRoman()
{
    const int32_t values[8] = {8, 8, 8, 8, 8, 8, 8, 8};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795778u)), "MAGIC", "SpellRadiiRoman", values);
}

/* 0x4B36A0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitRadiiViking()
{
    const int32_t values[8] = {8, 8, 0x32, 8, 8, 8, 8, 8};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795718u)), "MAGIC", "SpellRadiiViking", values);
}

/* 0x4B3700 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitRadiiMaya()
{
    const int32_t values[8] = {8, 8, 8, 8, 8, 8, 8, 8};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795838u)), "MAGIC", "SpellRadiiMaya", values);
}

/* 0x4B3760 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitRadiiDark()
{
    const int32_t values[8] = {8, 8, 8, 8, 8, 8, 8, 8};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795408u)), "MAGIC", "SpellRadiiDark", values);
}

/* 0x4B37C0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitRadiiTrojan()
{
    const int32_t values[8] = {8, 8, 8, 8, 0x14, 8, 8, 8};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007952E0u)), "MAGIC", "SpellRadiiTrojan", values);
}

/* 0x4B3CA0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitDurationsMaya()
{
    const int32_t values[8] = {0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x00};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007956C8u)), "MAGIC", "SpellDurationsMaya", values);
}

/* 0x4B3D00 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitDurationsDark()
{
    const int32_t values[8] = {0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x00};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795028u)), "MAGIC", "SpellDurationsDark", values);
}

/* 0x4B3D60 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitDurationsTrojan()
{
    const int32_t values[8] = {0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0xC8};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795490u)), "MAGIC", "SpellDurationsTrojan", values);
}

/* 0x4B3010 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitEffectsRoman()
{
    const int32_t values[8] = {0x18, 0x1B, 0x30, 0x1E, 0x27, 0x31, 0x23, 0x24};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795740u)), "MAGIC", "SpellEffectsRoman", values);
}

/* 0x4B3100 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitSoundEffectsRoman()
{
    const int32_t values[8] = {0x41, 0x43, 0x4A, 0x40, 0x48, 0x4B, 0x44, 0x53};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007957A0u)), "MAGIC", "SpellSoundEffectsRoman", values);
}

/* 0x4B3160 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitEffectsViking()
{
    const int32_t values[8] = {0x18, 0x1B, 0x2A, 0x1E, 0x2C, 0x21, 0x2E, 0x00};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795000u)), "MAGIC", "SpellEffectsViking", values);
}

/* 0x4B31C0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitSoundEffectsViking()
{
    const int32_t values[8] = {0x41, 0x43, 0x49, 0x40, 0x52, 0x46, 0x3C, 0x3E};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795590u)), "MAGIC", "SpellSoundEffectsViking", values);
}

/* 0x4B3820 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitLimitsMinRoman()
{
    const int32_t values[8] = {0x03, 0x0A, 0x28, 0x0A, 0x0A, 0x0A, 0x0A, 0x28};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795270u)), "MAGIC", "SpellLimitsMinRoman", values);
}

/* 0x4B3880 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitLimitsMinViking()
{
    const int32_t values[8] = {3, 10, 3, 10, 10, 10, 10, 10};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795610u)), "MAGIC", "SpellLimitsMinViking", values);
}

/* 0x4B38E0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitLimitsMinMaya()
{
    const int32_t values[8] = {3, 10, 10, 10, 10, 10, 10, 4};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00794FB0u)), "MAGIC", "SpellLimitsMinMaya", values);
}

/* 0x4B3940 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitLimitsMinDark()
{
    const int32_t values[8] = {3, 10, 10, 10, 10, 10, 10, 4};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795638u)), "MAGIC", "SpellLimitsMinDark", values);
}

/* 0x4B39A0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitLimitsMinTrojan()
{
    const int32_t values[8] = {3, 10, 10, 10, 10, 10, 10, 4};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007950A8u)), "MAGIC", "SpellLimitsMinTrojan", values);
}

/* 0x4B3A00 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitLimitsMaxRoman()
{
    const int32_t values[8] = {5, 10, 0x3C, 10, 10, 10, 10, 0x3C};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795248u)), "MAGIC", "SpellLimitsMaxRoman", values);
}

/* 0x4B3A60 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitLimitsMaxViking()
{
    const int32_t values[8] = {5, 10, 6, 10, 10, 10, 10, 10};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007951F8u)), "MAGIC", "SpellLimitsMaxViking", values);
}

/* 0x4B3AC0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitLimitsMaxMaya()
{
    const int32_t values[8] = {5, 10, 10, 10, 10, 10, 10, 8};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795140u)), "MAGIC", "SpellLimitsMaxMaya", values);
}

/* 0x4B3B20 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitLimitsMaxDark()
{
    const int32_t values[8] = {5, 10, 10, 10, 10, 10, 10, 8};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00795308u)), "MAGIC", "SpellLimitsMaxDark", values);
}

/* 0x4B3B80 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitLimitsMaxTrojan()
{
    const int32_t values[8] = {5, 10, 10, 10, 10, 10, 10, 10};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007956A0u)), "MAGIC", "SpellLimitsMaxTrojan", values);
}

/* 0x4B3BE0 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitDurationsRoman()
{
    const int32_t values[8] = {0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x007956F0u)), "MAGIC", "SpellDurationsRoman", values);
}

/* 0x4B3C40 (cdecl; plain ret; eax = the constructor's result) */
TStaticConfigIntArray *SpellConfigs::InitDurationsViking()
{
    const int32_t values[8] = {0x14, 0x14, 0x32, 0x14, 0x14, 0x14, 0x14, 0x14};
    return PresentConfigs::Construct(reinterpret_cast<void *>(EXE_ADDRESS(0x00794F88u)), "MAGIC", "SpellDurationsViking", values);
}

} /* namespace config */

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitEffectsRoman(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitEffectsRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitSoundEffectsRoman(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitSoundEffectsRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitEffectsViking(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitEffectsViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitSoundEffectsViking(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitSoundEffectsViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMinRoman(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitLimitsMinRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitDurationsMaya(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitDurationsMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitDurationsDark(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitDurationsDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitDurationsTrojan(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitDurationsTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitEffectsMaya(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitEffectsMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitSoundEffectsMaya(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitSoundEffectsMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitEffectsDark(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitEffectsDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitSoundEffectsDark(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitSoundEffectsDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitEffectsTrojan(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitEffectsTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitSoundEffectsTrojan(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitSoundEffectsTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitCostsRoman(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitCostsRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitCostsViking(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitCostsViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitCostsMaya(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitCostsMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitCostsDark(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitCostsDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitCostsTrojan(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitCostsTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitRadiiRoman(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitRadiiRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitRadiiViking(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitRadiiViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitRadiiMaya(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitRadiiMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitRadiiDark(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitRadiiDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitRadiiTrojan(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitRadiiTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMinViking(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitLimitsMinViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMinMaya(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitLimitsMinMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMinDark(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitLimitsMinDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMinTrojan(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitLimitsMinTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMaxRoman(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitLimitsMaxRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMaxViking(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitLimitsMaxViking();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMaxMaya(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitLimitsMaxMaya();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMaxDark(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitLimitsMaxDark();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMaxTrojan(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitLimitsMaxTrojan();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitDurationsRoman(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitDurationsRoman();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitDurationsViking(void)
{
    config::TStaticConfigIntArray *const result = config::SpellConfigs::InitDurationsViking();
    S4R_NO_TAIL_JUMP();
    return result;
}
