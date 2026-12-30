/* engine/ExeFile.hpp - what the rebuild takes from the file of the running exe (S4_Main.exe, or the one S4REBUILD_EXE makes
 * the launcher start): the build's time stamp, the CD directory and the resources. Read from the file, not from the loaded
 * image. */
#ifndef S4R_ENGINE_EXEFILE_HPP
#define S4R_ENGINE_EXEFILE_HPP

#include <windows.h>

#include <stdint.h>

namespace engine {

class ExeFile {
public:
    /* reads the file of the process's exe; false when it cannot be read or is too short. Kernel32 only: DllMain calls it. */
    static bool Load();

    /* TimeDateStamp of the file header; 0 before a successful Load() */
    static uint32_t TimeDateStamp();

    /* the directory between CD drive and file name (RVA 0x1DA928): empty in the exe without a CD check (GOG), "S4" in the one
       with it (Gold+); empty before a successful Load() */
    static const char *CdDirectory();

    /* the exe mapped as a data file, for its resources (icon group 0x72, dialog 0x79, version); mapped on the first call,
       which must not be in DllMain; nullptr when it cannot be mapped */
    static HMODULE Resources();
};

} // namespace engine

#endif
