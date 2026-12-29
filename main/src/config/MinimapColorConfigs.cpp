/*
 * MinimapColorConfigs.cpp - the start-up initialisers of the three TStaticConfigIntArray globals of section "MINIMAP_COLORS" (see
 * MinimapColorConfigs.hpp)
 */
#include "game/MiniMapPaletteState.hpp"
#include "s4.h"
#include "config/MinimapColorConfigs.hpp"

namespace config {

namespace {
/* the section name of the three globals (0x65D590) */
const char *const kMinimapColorsSection = "MINIMAP_COLORS";
}

/* 0x4F08E0 (cdecl; no argument; plain ret; eax = the result of 0x4F0910) */
TStaticConfigIntArray *MinimapColorConfigs::InitRed()
{
    const int32_t values[4] = {0xFF, 0xFF, 0xFF, 0xBF};
    return reinterpret_cast<TStaticConfigIntArray *>(::game::MiniMapPaletteState::Instance().redVariable)
        ->Initialise(kMinimapColorsSection, "R", values);
}

/* 0x4F09B0 (cdecl; no argument; plain ret; eax = the result of 0x4F0910) */
TStaticConfigIntArray *MinimapColorConfigs::InitGreen()
{
    const int32_t values[4] = {0xFF, 0xFF, 0xFF, 0xBF};
    return reinterpret_cast<TStaticConfigIntArray *>(::game::MiniMapPaletteState::Instance().greenVariable)
        ->Initialise(kMinimapColorsSection, "G", values);
}

/* 0x4F0A10 (cdecl; no argument; plain ret; eax = the result of 0x4F0910) */
TStaticConfigIntArray *MinimapColorConfigs::InitBlue()
{
    const int32_t values[4] = {0xFF, 0xFF, 0xFF, 0xBF};
    return reinterpret_cast<TStaticConfigIntArray *>(::game::MiniMapPaletteState::Instance().blueVariable)
        ->Initialise(kMinimapColorsSection, "B", values);
}

} /* namespace config */

config::TStaticConfigIntArray *CC_CDECL S4R_MinimapColorConfigs_InitRed(void)
{
    config::TStaticConfigIntArray *const result = config::MinimapColorConfigs::InitRed();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_MinimapColorConfigs_InitGreen(void)
{
    config::TStaticConfigIntArray *const result = config::MinimapColorConfigs::InitGreen();
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray *CC_CDECL S4R_MinimapColorConfigs_InitBlue(void)
{
    config::TStaticConfigIntArray *const result = config::MinimapColorConfigs::InitBlue();
    S4R_NO_TAIL_JUMP();
    return result;
}
