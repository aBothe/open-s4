/* config/SpellConfigs.hpp - the start-up initialisers of twenty-one TStaticConfigIntArray globals of the section "MAGIC" (the keys
 * SpellEffects*, SpellSoundEffects*, SpellCosts*, SpellRadii*, SpellDurations* and SpellLimitsMinRoman). GUESS: the class name comes from those keys; rename it when the real
 * owner is known.
 *
 * Each initialiser calls the TStaticConfigIntArray<7> constructor 0x4B3040 through PresentConfigs::Construct (thiscall, ten stack
 * arguments: the section, the key and eight ints; ret 0x28; returns the object) on a fixed global object, and returns the eax of that
 * call. Plain cdecl functions without argument. */
#ifndef S4R_CONFIG_SPELLCONFIGS_HPP
#define S4R_CONFIG_SPELLCONFIGS_HPP

#include "msvc6.h"
#include "config/TStaticConfigIntArray.hpp"

namespace config {
class SpellConfigs {
public:
    /* 0x4B3220 (cdecl, plain ret; returns eax): global 0x795530, key "SpellEffectsMaya" */
    static TStaticConfigIntArray *InitEffectsMaya();
    /* 0x4B3280 (cdecl, plain ret; returns eax): global 0x7954E0, key "SpellSoundEffectsMaya" */
    static TStaticConfigIntArray *InitSoundEffectsMaya();
    /* 0x4B32E0 (cdecl, plain ret; returns eax): global 0x795108, key "SpellEffectsDark" */
    static TStaticConfigIntArray *InitEffectsDark();
    /* 0x4B3340 (cdecl, plain ret; returns eax): global 0x795080, key "SpellSoundEffectsDark" */
    static TStaticConfigIntArray *InitSoundEffectsDark();
    /* 0x4B33A0 (cdecl, plain ret; returns eax): global 0x795568, key "SpellEffectsTrojan" */
    static TStaticConfigIntArray *InitEffectsTrojan();
    /* 0x4B3400 (cdecl, plain ret; returns eax): global 0x795350, key "SpellSoundEffectsTrojan" */
    static TStaticConfigIntArray *InitSoundEffectsTrojan();
    /* 0x4B3460 (cdecl, plain ret; returns eax): global 0x795508, key "SpellCostsRoman" */
    static TStaticConfigIntArray *InitCostsRoman();
    /* 0x4B34C0 (cdecl, plain ret; returns eax): global 0x7955E8, key "SpellCostsViking" */
    static TStaticConfigIntArray *InitCostsViking();
    /* 0x4B3520 (cdecl, plain ret; returns eax): global 0x7958F8, key "SpellCostsMaya" */
    static TStaticConfigIntArray *InitCostsMaya();
    /* 0x4B3580 (cdecl, plain ret; returns eax): global 0x795220, key "SpellCostsDark" */
    static TStaticConfigIntArray *InitCostsDark();
    /* 0x4B35E0 (cdecl, plain ret; returns eax): global 0x7950D0, key "SpellCostsTrojan" */
    static TStaticConfigIntArray *InitCostsTrojan();
    /* 0x4B3640 (cdecl, plain ret; returns eax): global 0x795778, key "SpellRadiiRoman" */
    static TStaticConfigIntArray *InitRadiiRoman();
    /* 0x4B36A0 (cdecl, plain ret; returns eax): global 0x795718, key "SpellRadiiViking" */
    static TStaticConfigIntArray *InitRadiiViking();
    /* 0x4B3700 (cdecl, plain ret; returns eax): global 0x795838, key "SpellRadiiMaya" */
    static TStaticConfigIntArray *InitRadiiMaya();
    /* 0x4B3760 (cdecl, plain ret; returns eax): global 0x795408, key "SpellRadiiDark" */
    static TStaticConfigIntArray *InitRadiiDark();
    /* 0x4B37C0 (cdecl, plain ret; returns eax): global 0x7952E0, key "SpellRadiiTrojan" */
    static TStaticConfigIntArray *InitRadiiTrojan();
    /* 0x4B3CA0 (cdecl, plain ret; returns eax): global 0x7956C8, key "SpellDurationsMaya" */
    static TStaticConfigIntArray *InitDurationsMaya();
    /* 0x4B3D00 (cdecl, plain ret; returns eax): global 0x795028, key "SpellDurationsDark" */
    static TStaticConfigIntArray *InitDurationsDark();
    /* 0x4B3D60 (cdecl, plain ret; returns eax): global 0x795490, key "SpellDurationsTrojan" */
    static TStaticConfigIntArray *InitDurationsTrojan();
    /* 0x4B3010 (cdecl, plain ret; returns eax): global 0x795740, key "SpellEffectsRoman" */
    static TStaticConfigIntArray *InitEffectsRoman();
    /* 0x4B3100 (cdecl, plain ret; returns eax): global 0x7957A0, key "SpellSoundEffectsRoman" */
    static TStaticConfigIntArray *InitSoundEffectsRoman();
    /* 0x4B3160 (cdecl, plain ret; returns eax): global 0x795000, key "SpellEffectsViking" */
    static TStaticConfigIntArray *InitEffectsViking();
    /* 0x4B31C0 (cdecl, plain ret; returns eax): global 0x795590, key "SpellSoundEffectsViking" */
    static TStaticConfigIntArray *InitSoundEffectsViking();
    /* 0x4B3820 (cdecl, plain ret; returns eax): global 0x795270, key "SpellLimitsMinRoman" */
    static TStaticConfigIntArray *InitLimitsMinRoman();
    /* 0x4B3880 (cdecl, plain ret; returns eax): global 0x795610, key "SpellLimitsMinViking" */
    static TStaticConfigIntArray *InitLimitsMinViking();
    /* 0x4B38E0 (cdecl, plain ret; returns eax): global 0x794FB0, key "SpellLimitsMinMaya" */
    static TStaticConfigIntArray *InitLimitsMinMaya();
    /* 0x4B3940 (cdecl, plain ret; returns eax): global 0x795638, key "SpellLimitsMinDark" */
    static TStaticConfigIntArray *InitLimitsMinDark();
    /* 0x4B39A0 (cdecl, plain ret; returns eax): global 0x7950A8, key "SpellLimitsMinTrojan" */
    static TStaticConfigIntArray *InitLimitsMinTrojan();
    /* 0x4B3A00 (cdecl, plain ret; returns eax): global 0x795248, key "SpellLimitsMaxRoman" */
    static TStaticConfigIntArray *InitLimitsMaxRoman();
    /* 0x4B3A60 (cdecl, plain ret; returns eax): global 0x7951F8, key "SpellLimitsMaxViking" */
    static TStaticConfigIntArray *InitLimitsMaxViking();
    /* 0x4B3AC0 (cdecl, plain ret; returns eax): global 0x795140, key "SpellLimitsMaxMaya" */
    static TStaticConfigIntArray *InitLimitsMaxMaya();
    /* 0x4B3B20 (cdecl, plain ret; returns eax): global 0x795308, key "SpellLimitsMaxDark" */
    static TStaticConfigIntArray *InitLimitsMaxDark();
    /* 0x4B3B80 (cdecl, plain ret; returns eax): global 0x7956A0, key "SpellLimitsMaxTrojan" */
    static TStaticConfigIntArray *InitLimitsMaxTrojan();
    /* 0x4B3BE0 (cdecl, plain ret; returns eax): global 0x7956F0, key "SpellDurationsRoman" */
    static TStaticConfigIntArray *InitDurationsRoman();
    /* 0x4B3C40 (cdecl, plain ret; returns eax): global 0x794F88, key "SpellDurationsViking" */
    static TStaticConfigIntArray *InitDurationsViking();

    /* the global objects the initialisers construct, named after their keys */
    static TStaticConfigIntArray &SpellEffectsMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795530 */
    static TStaticConfigIntArray &SpellSoundEffectsMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7954E0 */
    static TStaticConfigIntArray &SpellEffectsDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795108 */
    static TStaticConfigIntArray &SpellSoundEffectsDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795080 */
    static TStaticConfigIntArray &SpellEffectsTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795568 */
    static TStaticConfigIntArray &SpellSoundEffectsTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795350 */
    static TStaticConfigIntArray &SpellCostsRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795508 */
    static TStaticConfigIntArray &SpellCostsViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7955E8 */
    static TStaticConfigIntArray &SpellCostsMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7958F8 */
    static TStaticConfigIntArray &SpellCostsDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795220 */
    static TStaticConfigIntArray &SpellCostsTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7950D0 */
    static TStaticConfigIntArray &SpellRadiiRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795778 */
    static TStaticConfigIntArray &SpellRadiiViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795718 */
    static TStaticConfigIntArray &SpellRadiiMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795838 */
    static TStaticConfigIntArray &SpellRadiiDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795408 */
    static TStaticConfigIntArray &SpellRadiiTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7952E0 */
    static TStaticConfigIntArray &SpellDurationsMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7956C8 */
    static TStaticConfigIntArray &SpellDurationsDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795028 */
    static TStaticConfigIntArray &SpellDurationsTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795490 */
    static TStaticConfigIntArray &SpellEffectsRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795740 */
    static TStaticConfigIntArray &SpellSoundEffectsRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7957A0 */
    static TStaticConfigIntArray &SpellEffectsViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795000 */
    static TStaticConfigIntArray &SpellSoundEffectsViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795590 */
    static TStaticConfigIntArray &SpellLimitsMinRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795270 */
    static TStaticConfigIntArray &SpellLimitsMinViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795610 */
    static TStaticConfigIntArray &SpellLimitsMinMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x794FB0 */
    static TStaticConfigIntArray &SpellLimitsMinDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795638 */
    static TStaticConfigIntArray &SpellLimitsMinTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7950A8 */
    static TStaticConfigIntArray &SpellLimitsMaxRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795248 */
    static TStaticConfigIntArray &SpellLimitsMaxViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7951F8 */
    static TStaticConfigIntArray &SpellLimitsMaxMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795140 */
    static TStaticConfigIntArray &SpellLimitsMaxDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795308 */
    static TStaticConfigIntArray &SpellLimitsMaxTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7956A0 */
    static TStaticConfigIntArray &SpellDurationsRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7956F0 */
    static TStaticConfigIntArray &SpellDurationsViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x794F88 */
};
}

/* hook thunks of the initialisers above (file scope; cdecl, no argument, plain ret) */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitEffectsMaya(void);        /* 0x4B3220 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitSoundEffectsMaya(void);   /* 0x4B3280 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitEffectsDark(void);        /* 0x4B32E0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitSoundEffectsDark(void);   /* 0x4B3340 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitEffectsTrojan(void);      /* 0x4B33A0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitSoundEffectsTrojan(void); /* 0x4B3400 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitCostsRoman(void);         /* 0x4B3460 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitCostsViking(void);        /* 0x4B34C0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitCostsMaya(void);          /* 0x4B3520 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitCostsDark(void);          /* 0x4B3580 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitCostsTrojan(void);        /* 0x4B35E0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitRadiiRoman(void);         /* 0x4B3640 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitRadiiViking(void);        /* 0x4B36A0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitRadiiMaya(void);          /* 0x4B3700 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitRadiiDark(void);          /* 0x4B3760 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitRadiiTrojan(void);        /* 0x4B37C0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitDurationsMaya(void);      /* 0x4B3CA0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitDurationsDark(void);      /* 0x4B3D00 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitDurationsTrojan(void);    /* 0x4B3D60 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitEffectsRoman(void);       /* 0x4B3010 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitSoundEffectsRoman(void);  /* 0x4B3100 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitEffectsViking(void);      /* 0x4B3160 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitSoundEffectsViking(void); /* 0x4B31C0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMinRoman(void);     /* 0x4B3820 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMinViking(void);    /* 0x4B3880 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMinMaya(void);      /* 0x4B38E0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMinDark(void);      /* 0x4B3940 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMinTrojan(void);    /* 0x4B39A0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMaxRoman(void);     /* 0x4B3A00 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMaxViking(void);    /* 0x4B3A60 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMaxMaya(void);      /* 0x4B3AC0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMaxDark(void);      /* 0x4B3B20 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitLimitsMaxTrojan(void);    /* 0x4B3B80 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitDurationsRoman(void);     /* 0x4B3BE0 */
config::TStaticConfigIntArray *CC_CDECL S4R_SpellConfigs_InitDurationsViking(void);    /* 0x4B3C40 */

#endif
