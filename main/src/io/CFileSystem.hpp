/* io/CFileSystem.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CFILESYSTEM_HPP
#define S4R_CFILESYSTEM_HPP

#include "msvc6.h"

/* object at 0x7B89B0 (pointer at 0x65380C): vfunc 1 = start-up check, vfunc 2 = find a file through the game's file system */
namespace io {
class CFileSystem {
public:
    /* the pointer at 0x65380C: the game\'s file system (the object at 0x7B89B0) */
    static CFileSystem *&Current() { return GAME_VAR(CFileSystem *, EXE_ADDRESS(0x0065380C)); }
    bool StartupCheck(int a) { return ((bool (CC_THISCALL *)(io::CFileSystem *, int))VFUNC(this, 1))(this, a); }
    /* std::string out; returns whether a file matching `pattern` was found */
    bool FindFile(msvc6::MsvcString *out, const char *pattern, int flags)
    {
        return ((bool (CC_THISCALL *)(io::CFileSystem *, msvc6::MsvcString *, const char *, int))VFUNC(this, 2))(this, out, pattern, flags);
    }
};
}

#endif
