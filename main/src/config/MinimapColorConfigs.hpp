/* config/MinimapColorConfigs.hpp - the start-up initialisers of three TStaticConfigIntArray globals of section "MINIMAP_COLORS" (keys
 * "R", "G" and "B"). GUESS: the class name comes from the section; the keys are the colour channels.
 *
 * Each initialiser calls the four-int TStaticConfigIntArray::Initialise (0x4F0910, thiscall, six stack arguments; ret 0x18) on a
 * fixed global object with the values 0xFF, 0xFF, 0xFF, 0xBF, and returns the eax of that call (the object). Its CRT wrapper
 * (0x4F08E0, 0x4F09B0, 0x4F0A10) calls it, registers the destructor with atexit and discards eax. */
#ifndef S4R_CONFIG_MINIMAPCOLORCONFIGS_HPP
#define S4R_CONFIG_MINIMAPCOLORCONFIGS_HPP

#include "msvc6.h"
#include "config/TStaticConfigIntArray.hpp"

namespace config {
class MinimapColorConfigs {
public:
    /* 0x4F08E0 (cdecl, no argument, plain ret; returns eax): global 0x7D14F0, section "MINIMAP_COLORS", key "R" (0x65D5A0) */
    static TStaticConfigIntArray<4> *InitRed();
    /* 0x4F09B0 (cdecl, no argument, plain ret; returns eax): global 0x7D14D8, section "MINIMAP_COLORS", key "G" (0x65D604) */
    static TStaticConfigIntArray<4> *InitGreen();
    /* 0x4F0A10 (cdecl, no argument, plain ret; returns eax): global 0x7D14C0, section "MINIMAP_COLORS", key "B" (0x65D608) */
    static TStaticConfigIntArray<4> *InitBlue();
};
}

/* hook thunks of the initialisers above (file scope; cdecl, no argument, plain ret) */
config::TStaticConfigIntArray<4> *CC_CDECL S4R_MinimapColorConfigs_InitRed(void);   /* 0x4F08E0 */
config::TStaticConfigIntArray<4> *CC_CDECL S4R_MinimapColorConfigs_InitGreen(void); /* 0x4F09B0 */
config::TStaticConfigIntArray<4> *CC_CDECL S4R_MinimapColorConfigs_InitBlue(void);  /* 0x4F0A10 */

#endif
