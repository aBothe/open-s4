/* config/PresentConfigs.hpp - the start-up initialisers of eleven TStaticConfigIntArray globals of the section "MAGIC" (the keys
 * PresentGoods*, PresentChances* and PresentAmounts*). GUESS: the class name comes from those keys; rename it when the real owner is
 * known.
 *
 * Each initialiser calls the TStaticConfigIntArray<7> constructor 0x4B3040 (thiscall, ten stack arguments: the section, the key and
 * eight ints; ret 0x28; returns the object) on a fixed global object, and returns the eax of that call. Its wrappers (0x4B3F90,
 * 0x4B4000, ...) call it, register the destructor with atexit (0x5B0204) and discard eax. */
#ifndef S4R_CONFIG_PRESENTCONFIGS_HPP
#define S4R_CONFIG_PRESENTCONFIGS_HPP

#include "msvc6.h"
#include "config/TStaticConfigIntArray.hpp"

namespace config {
class PresentConfigs {
public:
    /* Shared body of the initialisers: calls the constructor 0x4B3040 on the object with the section, the key and the eight
     * values v[0..7] (thiscall, ten stack arguments; the constructor's ret 0x28). Returns the constructor's eax (the object). */
    static TStaticConfigIntArray *Construct(void *object, const char *section, const char *key, const int32_t (&v)[8]);

    /* 0x4B3F40 (cdecl, no argument, plain ret; returns eax): global 0x7953D0, key "PresentGoodsTrojan" */
    static TStaticConfigIntArray *InitGoodsTrojan();
    /* 0x4B3FA0 (cdecl, plain ret; returns eax): global 0x795870, key "PresentChancesRoman" */
    static TStaticConfigIntArray *InitChancesRoman();
    /* 0x4B4010 (cdecl, plain ret; returns eax): global 0x794F60, key "PresentChancesViking" */
    static TStaticConfigIntArray *InitChancesViking();
    /* 0x4B4080 (cdecl, plain ret; returns eax): global 0x794FD8, key "PresentChancesMaya" */
    static TStaticConfigIntArray *InitChancesMaya();
    /* 0x4B40F0 (cdecl, plain ret; returns eax): global 0x795468, key "PresentChancesDark" */
    static TStaticConfigIntArray *InitChancesDark();
    /* 0x4B4160 (cdecl, plain ret; returns eax): global 0x7954B8, key "PresentChancesTrojan" */
    static TStaticConfigIntArray *InitChancesTrojan();
    /* 0x4B41D0 (cdecl, plain ret; returns eax): global 0x795168, key "PresentAmountsRoman" */
    static TStaticConfigIntArray *InitAmountsRoman();
    /* 0x4B4230 (cdecl, plain ret; returns eax): global 0x7957D8, key "PresentAmountsViking" */
    static TStaticConfigIntArray *InitAmountsViking();
    /* 0x4B4290 (cdecl, plain ret; returns eax): global 0x795430, key "PresentAmountsMaya" */
    static TStaticConfigIntArray *InitAmountsMaya();
    /* 0x4B42F0 (cdecl, plain ret; returns eax): global 0x795800, key "PresentAmountsDark" */
    static TStaticConfigIntArray *InitAmountsDark();
    /* 0x4B4350 (cdecl, plain ret; returns eax): global 0x795378, key "PresentAmountsTrojan" */
    static TStaticConfigIntArray *InitAmountsTrojan();
    /* 0x4B3DC0 (cdecl, plain ret; returns eax): global 0x7958D0, key "PresentGoodsRoman" */
    static TStaticConfigIntArray *InitGoodsRoman();
    /* 0x4B3E20 (cdecl, plain ret; returns eax): global 0x795898, key "PresentGoodsViking" */
    static TStaticConfigIntArray *InitGoodsViking();
    /* 0x4B3E80 (cdecl, plain ret; returns eax): global 0x795298, key "PresentGoodsMaya" */
    static TStaticConfigIntArray *InitGoodsMaya();
    /* 0x4B3EE0 (cdecl, plain ret; returns eax): global 0x7951C0, key "PresentGoodsDark" */
    static TStaticConfigIntArray *InitGoodsDark();

    /* the global objects the initialisers construct, named after their keys */
    static TStaticConfigIntArray &PresentGoodsTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7953D0 */
    static TStaticConfigIntArray &PresentChancesRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795870 */
    static TStaticConfigIntArray &PresentChancesViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x794F60 */
    static TStaticConfigIntArray &PresentChancesMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x794FD8 */
    static TStaticConfigIntArray &PresentChancesDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795468 */
    static TStaticConfigIntArray &PresentChancesTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7954B8 */
    static TStaticConfigIntArray &PresentAmountsRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795168 */
    static TStaticConfigIntArray &PresentAmountsViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7957D8 */
    static TStaticConfigIntArray &PresentAmountsMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795430 */
    static TStaticConfigIntArray &PresentAmountsDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795800 */
    static TStaticConfigIntArray &PresentAmountsTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795378 */
    static TStaticConfigIntArray &PresentGoodsRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7958D0 */
    static TStaticConfigIntArray &PresentGoodsViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795898 */
    static TStaticConfigIntArray &PresentGoodsMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x795298 */
    static TStaticConfigIntArray &PresentGoodsDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray)]{}; return reinterpret_cast<TStaticConfigIntArray &>(storage); } /* 0x7951C0 */
};
}

/* hook thunks of the initialisers above (file scope; cdecl, no argument, plain ret) */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitGoodsTrojan(void);     /* 0x4B3F40 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitChancesRoman(void);    /* 0x4B3FA0 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitChancesViking(void);   /* 0x4B4010 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitChancesMaya(void);     /* 0x4B4080 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitChancesDark(void);     /* 0x4B40F0 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitChancesTrojan(void);   /* 0x4B4160 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitAmountsRoman(void);    /* 0x4B41D0 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitAmountsViking(void);   /* 0x4B4230 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitAmountsMaya(void);     /* 0x4B4290 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitAmountsDark(void);     /* 0x4B42F0 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitAmountsTrojan(void);   /* 0x4B4350 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitGoodsRoman(void);      /* 0x4B3DC0 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitGoodsViking(void);     /* 0x4B3E20 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitGoodsMaya(void);       /* 0x4B3E80 */
config::TStaticConfigIntArray *CC_CDECL S4R_PresentConfigs_InitGoodsDark(void);       /* 0x4B3EE0 */

#endif
