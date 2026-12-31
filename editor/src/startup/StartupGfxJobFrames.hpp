/* StartupGfxJobFrames.hpp - the frame count of a job of the editor's GfxManager (S4Editor.exe): the hook entry point of
 * StartupGfxJobFrames.cpp. */
#ifndef S4E_STARTUP_STARTUPGFXJOBFRAMES_HPP
#define S4E_STARTUP_STARTUPGFXJOBFRAMES_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace startup {

/* 0x403420 (thiscall, three stack arguments: the file, the job and the direction; ret 0xC; returns eax = the number of frames
 * of the job in that direction, 1 for a file that is not loaded). Name from its trace text, "GetJobFrameCount() for unloaded
 * gfx %d file called". */
uintptr_t CC_THISCALL S4R_GfxManager_GetJobFrameCount(void *self, uintptr_t file, uintptr_t job, uintptr_t direction);

} // namespace startup
} // namespace editor

#endif
