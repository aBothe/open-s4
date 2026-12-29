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
    static TStaticConfigIntArray<8> *Construct(void *object, const char *section, const char *key, const int32_t (&v)[8]);

    /* 0x4B3F40 (cdecl, no argument, plain ret; returns eax): global 0x7953D0, key "PresentGoodsTrojan" */
    static TStaticConfigIntArray<8> *InitGoodsTrojan();
    /* 0x4B3FA0 (cdecl, plain ret; returns eax): global 0x795870, key "PresentChancesRoman" */
    static TStaticConfigIntArray<8> *InitChancesRoman();
    /* 0x4B4010 (cdecl, plain ret; returns eax): global 0x794F60, key "PresentChancesViking" */
    static TStaticConfigIntArray<8> *InitChancesViking();
    /* 0x4B4080 (cdecl, plain ret; returns eax): global 0x794FD8, key "PresentChancesMaya" */
    static TStaticConfigIntArray<8> *InitChancesMaya();
    /* 0x4B40F0 (cdecl, plain ret; returns eax): global 0x795468, key "PresentChancesDark" */
    static TStaticConfigIntArray<8> *InitChancesDark();
    /* 0x4B4160 (cdecl, plain ret; returns eax): global 0x7954B8, key "PresentChancesTrojan" */
    static TStaticConfigIntArray<8> *InitChancesTrojan();
    /* 0x4B41D0 (cdecl, plain ret; returns eax): global 0x795168, key "PresentAmountsRoman" */
    static TStaticConfigIntArray<8> *InitAmountsRoman();
    /* 0x4B4230 (cdecl, plain ret; returns eax): global 0x7957D8, key "PresentAmountsViking" */
    static TStaticConfigIntArray<8> *InitAmountsViking();
    /* 0x4B4290 (cdecl, plain ret; returns eax): global 0x795430, key "PresentAmountsMaya" */
    static TStaticConfigIntArray<8> *InitAmountsMaya();
    /* 0x4B42F0 (cdecl, plain ret; returns eax): global 0x795800, key "PresentAmountsDark" */
    static TStaticConfigIntArray<8> *InitAmountsDark();
    /* 0x4B4350 (cdecl, plain ret; returns eax): global 0x795378, key "PresentAmountsTrojan" */
    static TStaticConfigIntArray<8> *InitAmountsTrojan();
    /* 0x4B3DC0 (cdecl, plain ret; returns eax): global 0x7958D0, key "PresentGoodsRoman" */
    static TStaticConfigIntArray<8> *InitGoodsRoman();
    /* 0x4B3E20 (cdecl, plain ret; returns eax): global 0x795898, key "PresentGoodsViking" */
    static TStaticConfigIntArray<8> *InitGoodsViking();
    /* 0x4B3E80 (cdecl, plain ret; returns eax): global 0x795298, key "PresentGoodsMaya" */
    static TStaticConfigIntArray<8> *InitGoodsMaya();
    /* 0x4B3EE0 (cdecl, plain ret; returns eax): global 0x7951C0, key "PresentGoodsDark" */
    static TStaticConfigIntArray<8> *InitGoodsDark();

    /* the global objects the initialisers construct, named after their keys */
    static TStaticConfigIntArray<8> &PresentGoodsTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x7953D0 */
    static TStaticConfigIntArray<8> &PresentChancesRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x795870 */
    static TStaticConfigIntArray<8> &PresentChancesViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x794F60 */
    static TStaticConfigIntArray<8> &PresentChancesMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x794FD8 */
    static TStaticConfigIntArray<8> &PresentChancesDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x795468 */
    static TStaticConfigIntArray<8> &PresentChancesTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x7954B8 */
    static TStaticConfigIntArray<8> &PresentAmountsRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x795168 */
    static TStaticConfigIntArray<8> &PresentAmountsViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x7957D8 */
    static TStaticConfigIntArray<8> &PresentAmountsMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x795430 */
    static TStaticConfigIntArray<8> &PresentAmountsDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x795800 */
    static TStaticConfigIntArray<8> &PresentAmountsTrojan() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x795378 */
    static TStaticConfigIntArray<8> &PresentGoodsRoman() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x7958D0 */
    static TStaticConfigIntArray<8> &PresentGoodsViking() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x795898 */
    static TStaticConfigIntArray<8> &PresentGoodsMaya() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x795298 */
    static TStaticConfigIntArray<8> &PresentGoodsDark() { alignas(4) static uint8_t storage[sizeof(TStaticConfigIntArray<8>)]{}; return reinterpret_cast<TStaticConfigIntArray<8> &>(storage); } /* 0x7951C0 */
};
}

/* hook thunks of the initialisers above (file scope; cdecl, no argument, plain ret) */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitGoodsTrojan(void);     /* 0x4B3F40 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitChancesRoman(void);    /* 0x4B3FA0 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitChancesViking(void);   /* 0x4B4010 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitChancesMaya(void);     /* 0x4B4080 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitChancesDark(void);     /* 0x4B40F0 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitChancesTrojan(void);   /* 0x4B4160 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitAmountsRoman(void);    /* 0x4B41D0 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitAmountsViking(void);   /* 0x4B4230 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitAmountsMaya(void);     /* 0x4B4290 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitAmountsDark(void);     /* 0x4B42F0 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitAmountsTrojan(void);   /* 0x4B4350 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitGoodsRoman(void);      /* 0x4B3DC0 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitGoodsViking(void);     /* 0x4B3E20 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitGoodsMaya(void);       /* 0x4B3E80 */
config::TStaticConfigIntArray<8> *CC_CDECL S4R_PresentConfigs_InitGoodsDark(void);       /* 0x4B3EE0 */

#endif
