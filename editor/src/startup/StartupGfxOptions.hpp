/* StartupGfxOptions.hpp - the start-up option step of the editor's GfxManager (S4Editor.exe), the hook entry point of
 * StartupGfxOptions.cpp. */
#ifndef S4E_STARTUP_STARTUPGFXOPTIONS_HPP
#define S4E_STARTUP_STARTUPGFXOPTIONS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace startup {

/* 0x404F10 (stdcall, three stack arguments: mode, the first option byte and the second option byte; ret 0xC; returns eax).
 * It works on the GfxManager object of the global at 0x48DB10. Mode 1 enables the file 2 (EnableGfxFile(2, 10, 1, -1)) and
 * returns the address of the file's table entry + 0x14 (or 0); the other modes return 0. */
uintptr_t CC_STDCALL S4R_ApplyStartupGfxOptions(int32_t mode, uint32_t firstOption, uint32_t secondOption);

} // namespace startup
} // namespace editor

#endif
