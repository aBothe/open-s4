/**
 * @file CConfigManager_ZeroFullscreenMusicAndVideos.cpp
 * @brief CConfigManager::ZeroFullscreenMusicAndVideoSettings (0x4EBF10)
 */

/*
 * 0x4EBF10 (cdecl, no arguments; plain ret): the entries of Fullscreen and MusicEnabled (GAMESETTINGS) and of ShowVideos
 * (ADVGAMESETTINGS) are fetched through Current()->GetEntry (virtual slot 6), and virtual slot 8 of each entry is called with 0.
 * Current() is tested once; the original reads it again for each entry without a test, and so does the port.
 */
#include "msvc6.h"
#include "config/CConfigManager.hpp"

namespace {

/* virtual slot 8 of a configuration variable: the store of a raw dword (CStaticConfigVarInt: m_value; the base CConfigVar: no-op) */
void StoreRawZero(void *variable)
{
    ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(variable, 8))(variable, 0u);
}

} /* namespace */

namespace config {

void CC_CDECL CConfigManager::ZeroFullscreenMusicAndVideoSettings()
{
    if (Current() == nullptr)
        return;
    StoreRawZero(Current()->GetEntry("GAMESETTINGS", "Fullscreen"));
    StoreRawZero(Current()->GetEntry("GAMESETTINGS", "MusicEnabled"));
    StoreRawZero(Current()->GetEntry("ADVGAMESETTINGS", "ShowVideos"));
}

} /* namespace config */
