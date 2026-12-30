/* engine/ExeFile.hpp - what the rebuild takes from the file of the game's exe (S4_Main.exe, or the one S4REBUILD_EXE names):
 * its path, the build's time stamp and the CD directory. The exe is only read as data; S4Rebuild.exe is the process. */
#ifndef S4R_ENGINE_EXEFILE_HPP
#define S4R_ENGINE_EXEFILE_HPP

#include <windows.h>

#include <stdint.h>

namespace engine {

class ExeFile {
public:
    /* reads the file at path, the game's exe the launcher chose; false when it cannot be read or is too short */
    static bool Load(const char *path);

    /* the path given to Load(), empty before it */
    static const char *Path();

    /* TimeDateStamp of the file header; 0 before a successful Load() */
    static uint32_t TimeDateStamp();

    /* the directory between CD drive and file name (RVA 0x1DA928): empty in the exe without a CD check (GOG), "S4" in the one
       with it (Gold+); empty before a successful Load() */
    static const char *CdDirectory();

};

} // namespace engine

#endif
