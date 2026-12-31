/* UnloadedFileReportFlags.hpp - the byte flags of the frame tables that mark the files already reported as unloaded (the
 * exe's 0x463470). The original indexes them by the file (StartupGfxJobFrames) and by file + 0x14 (StartupGfxFileTables);
 * the 60 bytes cover both. They start at zero, as in the exe. */
#pragma once

#include <stdint.h>

namespace editor::startup {

inline uint8_t *UnloadedFileReportFlags() {
    static uint8_t flags[60] = {};
    return flags;
}

} // namespace editor::startup
