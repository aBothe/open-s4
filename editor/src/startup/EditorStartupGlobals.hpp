/* EditorStartupGlobals.hpp - globals of S4Editor.exe that the entry (0x405900, EditorStartup.cpp) reads or writes. They stay in
 * the exe's memory while original code still uses them (see Original.hpp). The names of the flags and counters are guesses
 * from how the entry and its neighbours use them. */
#pragma once

#include <stdint.h>

#include "Original.hpp"
#include "application/EditorApplicationGlobals.hpp"
#include "gfx/GfxRenderGlobals.hpp"

namespace editor::startup {

/* 0x46CE5E: 1 when the command line starts with '!' (the batch mode: no GfxEngine window, no map opened by the window) */
inline uint8_t &BatchModeFlag() { return OriginalGlobal<uint8_t>(0x46CE5E); }

/* 0x456F03: 1 when the Windows version is NT 4 (platform 2, major version 4); set once by the entry */
inline uint8_t &WindowsNt4Flag() { return *(reinterpret_cast<uint8_t *>(&::editor::gfx::RenderConfiguration().unknownFirst) + 3); }

/* 0x46CE70: the largest edition the engine allows (guess: the fallback mode of InitEngine's results 1 and 3) */
inline int32_t &EngineFallbackMode() { return OriginalGlobal<int32_t>(0x46CE70); }

/* 0x46C910: the edition number passed to SetEditionLetter (1 = E, 2 = G, 3 = O); lowered to the fallback mode */
inline int32_t &EditionNumber() { return OriginalGlobal<int32_t>(0x46C910); }

/* 0x46CE68: the tick counter address given to the GfxEngine (SetTickCounterAdress) */
inline uint32_t &GfxTickCounter() { return OriginalGlobal<uint32_t>(0x46CE68); }

constexpr int kDefaultMapFileBufferBytes = 0x20B;
/* 0x46CB35: the default map file name (size not known from the entry); "576_Demo.edm" is replaced by the source map folder
 * from the registry followed by that name */
inline char *DefaultMapFileBuffer() { return &OriginalGlobal<char>(0x46CB35); }

/* 0x463A00: the path of the map to open, posted to the main window as ViewAndFileCommand::OpenPendingMap */
constexpr int kOpenMapPathBufferBytes = 260;
/* 0x463A00: the path of the map to open (260 bytes, zero at the start) */
inline char *OpenMapPathBuffer() {
    static char path[kOpenMapPathBufferBytes] = {};
    return path;
}

constexpr int kVersionTextBufferBytes = 0x40;
/* 0x46CE0C: the version text ' Version %d.%d.%d' of the exe (the status bar text, guess) */
inline char *VersionTextBuffer() { return &OriginalGlobal<char>(0x46CE0C); }

constexpr int kFirstWindowClassBufferBytes = 0x20;
/* 0x46AC84: the first window class name, also the title of the main window (copied from the application's name) */
inline char *FirstWindowClassBuffer() { return &OriginalGlobal<char>(0x46AC84); }

/* 0x463B20: the second window class name: the first name followed by "ChildFrame" */
inline char *SecondWindowClassBuffer() { return ::editor::application::SecondWindowClassBuffer(); }

/* 0x4A87B8: the archive object of the exe (its entry points are in files/ArchiveEntryPoints.hpp); an address, not a value */
inline void *ArchiveObject() { return reinterpret_cast<void *>(OriginalAddress(static_cast<uintptr_t>(0x4A87B8))); }

} // namespace editor::startup
