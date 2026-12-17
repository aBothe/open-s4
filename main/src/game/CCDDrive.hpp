/* game/CCDDrive.hpp - the CD drive check of S4_Main.exe (RTTI CCDDrive, vtable 0x5DA930; the instance's +4 is a cache of the drive
 * type). Rebuilt here: DriveType (0x4DFE10), ProbeDrive (vtable slot 0, 0x4DFE50) and the file test FileExists (0x4DFDC0). */
#ifndef S4R_CCDDRIVE_HPP
#define S4R_CCDDRIVE_HPP

#include "msvc6.h"

class CCDDrive {
public:
    /* the vtable pointer (0x5DA930 for CCDDrive itself) */
    uintptr_t vtable;
    /* +4: the drive type cache; DriveType sets it to -1 when it is zero (the value is never read here) */
    int32_t driveTypeCache;
    /* +8: the drive letters of the eight table slots; index 0 is unused, 1..8 hold a letter or '.' */
    char driveLetters[9];

    /* 0x4DFE10 (thiscall, one stack argument, ret 4): GetDriveTypeA of "<letter>:\" */
    uint32_t DriveType(char letter);

    /* 0x4DFE50 (vtable slot 0, thiscall, one stack argument, ret 4): the letter is upper-cased; it must be A..Z and a CD-ROM drive.
     * The eight names of the table at 0x5DA904 (null entries skipped) are tried as "<letter>\<name>"; the index of the first one that
     * exists is returned, 0 when none does. */
    int ProbeDrive(char letter);

    /* 0x4DFEF0 (vtable slot 1, thiscall, one stack argument, ret 4): index 1..8 keeps its letter when ProbeDrive accepts it for that
     * index, else the entry becomes '.'; the stored letter is returned; an index outside 1..8 returns 0 and changes nothing */
    char SetDriveLetter(int32_t index);

    /* 0x4DFDC0 (cdecl, one argument): true when FindFirstFileA finds the path; a null or empty path finds nothing */
    static bool CC_CDECL FileExists(const char *path);
};

/* the hook entries (thiscall, one stack argument) */
uint32_t CC_THISCALL S4R_CCDDrive_DriveType(CCDDrive *self, char letter);
int CC_THISCALL S4R_CCDDrive_ProbeDrive(CCDDrive *self, char letter);
char CC_THISCALL S4R_CCDDrive_SetDriveLetter(CCDDrive *self, int32_t index);

#endif
