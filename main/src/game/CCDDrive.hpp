/* game/CCDDrive.hpp - the CD drive check of S4_Main.exe (RTTI CCDDrive, vtable 0x5DA930; the instance's +4 is a cache of the drive
 * type). The object is the game's file system: it sits at 0x7B89B0, and the pointer at 0x65380C (io::CFileSystem::Current) points to
 * it, so io::CFileSystem::StartupCheck and FindFile are its vtable slots 1 and 2 (defined in CCDDrive.cpp). Rebuilt here: DriveType
 * (0x4DFE10), ProbeDrive (virtual slot 0, 0x4DFE50), SetDriveLetter (virtual slot 1, 0x4DFEF0), FindOnDrive (virtual slot 2, 0x4E0050)
 * and the file test FileExists (0x4DFDC0). */
#ifndef S4R_CCDDRIVE_HPP
#define S4R_CCDDRIVE_HPP

#include "msvc6.h"
#include "msvc6_string.h"

class CCDDrive {
public:
    /* 0x4DFDA0 (thiscall, no arguments, ret 0; this comes back in eax): zeroes the cache and the nine drive letter bytes. The vptr
     * is the class's own (set by the constructor). Defined in CCDDrive.cpp. */
    CCDDrive();

    /* +4: the drive type cache; DriveType sets it to -1 when it is zero (the value is never read here) */
    int32_t driveTypeCache;
    /* +8: the drive letters of the eight table slots; index 0 is unused, 1..8 hold a letter or '.' */
    char driveLetters[9];

    /* 0x4DFE10 (thiscall, one stack argument, ret 4): GetDriveTypeA of "<letter>:\" */
    uint32_t DriveType(char letter);

    /* 0x4DFE50 (virtual, slot 0; thiscall, one stack argument, ret 4): the letter is upper-cased; it must be A..Z and a CD-ROM drive.
     * The eight names of the table at 0x5DA904 (null entries skipped) are tried as "<letter>\<name>"; the index of the first one that
     * exists is returned, 0 when none does. */
    virtual int ProbeDrive(char letter);

    /* 0x4DFEF0 (virtual, slot 1; thiscall, one stack argument, ret 4): index 1..8 keeps its letter when ProbeDrive accepts it for that
     * index, else the entry becomes '.'; the stored letter is returned; an index outside 1..8 returns 0 and changes nothing */
    virtual char SetDriveLetter(int32_t index);

    /* 0x4E0050 (virtual, slot 2; thiscall, three stack arguments: out (std::string *), name (const char *, null = ""), flags;
     * ret 0xC; returns bool). Bit 0x1 of flags with FileExists(name) stores ".\<name>" (".\" with bit 0x20000) and returns true.
     * Bit 0x400000 searches the drive letters 1..8 through SetDriveLetter (virtual slot 1) and tests "<letter>\<dir>\<name>"
     * with FileExists. Otherwise bit 0x2 selects drive 1, or the bits 1<<index (index 2..8) select the letters. A found letter other than
     * '@' stores its path (format with the letter; "<letter>\<dir>\" with bit 0x20000); no letter with bit 0x10000 stores
     * ".\<name>"; no letter otherwise stores the empty default name and returns false. Each store copies through the string. */
    virtual bool FindOnDrive(msvc6::MsvcString *out, const char *name, uint32_t flags);

    /* 0x4DFDC0 (cdecl, one argument): true when FindFirstFileA finds the path; a null or empty path finds nothing */
    static bool CC_CDECL FileExists(const char *path);

    /* 0x4DFE00 (cdecl, no arguments; ret 0; returns -1 in eax): the value DriveType stores in the cache when it is zero. The rebuilt
     * DriveType stores -1 itself, so the hook is only reached by old callers. Defined in CCDDrive_Sweep6.cpp. */
    static int32_t CC_CDECL DefaultCacheValue();
};

/* the hook entries (thiscall, one stack argument) */
CCDDrive *CC_THISCALL S4R_CCDDrive_ctor(CCDDrive *self); /* 0x4DFDA0 (ret 0, returns self) */
uint32_t CC_THISCALL S4R_CCDDrive_DriveType(CCDDrive *self, char letter);
int CC_THISCALL S4R_CCDDrive_ProbeDrive(CCDDrive *self, char letter);
char CC_THISCALL S4R_CCDDrive_SetDriveLetter(CCDDrive *self, int32_t index);
bool CC_THISCALL S4R_CCDDrive_FindOnDrive(CCDDrive *self, msvc6::MsvcString *out, const char *name, uint32_t flags); /* 0x4E0050 */

static_assert(offsetof(CCDDrive, driveTypeCache) == 0x4, "CCDDrive::driveTypeCache");
static_assert(offsetof(CCDDrive, driveLetters) == 0x8, "CCDDrive::driveLetters");
static_assert(sizeof(CCDDrive) == 0x14, "CCDDrive");

#endif
