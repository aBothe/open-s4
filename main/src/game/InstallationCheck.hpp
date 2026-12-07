/* game/InstallationCheck.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_INSTALLATIONCHECK_HPP
#define S4R_INSTALLATIONCHECK_HPP

#include "msvc6.h"

/* the file checks of the installation (CheckInstallation, 0x4E1920, is not rebuilt yet). Each table entry gives its
 * name (or number) and the flags it adds to the check's flags. */
struct SConfigFileEntry {   /* the table at 0x5DB980: ends with a null name */
    const char *name;
    int         pad;
    int         flags;
};
struct SGfxFileEntry {      /* the table at 0x5DBA40: ends with a negative number */
    int index;
    int pad;
    int flags;
};

/* 0x4e14e0: Config\<name>.cfg */
bool CC_CDECL S4R_CheckConfigFile(const char *name, int flags);
/* 0x4e1530: Gfx\<index>.gfx */
bool CC_CDECL S4R_CheckGfxFile(int index, int flags);
/* 0x4e1580: every entry of the config table, with the flags */
bool CC_CDECL S4R_CheckConfigFiles(int flags);
/* 0x4e15c0: every entry of the graphics table, with the flags */
bool CC_CDECL S4R_CheckGfxFiles(int flags);
/* 0x4e1600: CheckInstallationScript(flags): the check file, then the flag constants and the functions CheckFile and
   CheckFiles are registered and the script Script\Internal\CheckInstallation.txt is run; the result is the check flag */
bool CC_CDECL S4R_CheckInstallationScript(int flags);

#endif