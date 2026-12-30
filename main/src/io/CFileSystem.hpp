/* io/CFileSystem.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CFILESYSTEM_HPP
#define S4R_CFILESYSTEM_HPP

#include "msvc6.h"

/* object at 0x7B89B0 (pointer at 0x65380C): the CD drive object (CCDDrive, game/CCDDrive.hpp). Its start-up check and file search are
 * the CCDDrive members SetDriveLetter and FindOnDrive; the two members are defined in game/CCDDrive.cpp. */
namespace io {
class CFileSystem {
public:
    /* the pointer at 0x65380C: the game\'s file system (the object at 0x7B89B0) */
    static CFileSystem *Current()
    {
        alignas(4) static uint8_t storage[0x14]; /* a CCDDrive; zero until the startup list constructs it */
        return reinterpret_cast<CFileSystem *>(storage);
    }
    bool StartupCheck(int a);
    /* std::string out; returns whether a file matching `pattern` was found */
    bool FindFile(msvc6::MsvcString *out, const char *pattern, int flags);
};
}

#endif
