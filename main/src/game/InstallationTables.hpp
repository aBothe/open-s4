/* game/InstallationTables.hpp - the installation check's tables of files (read by InstallationCheck.cpp). The struct is new:
 * no class owns the two addresses. Holds only static accessors. */
#ifndef S4R_INSTALLATIONTABLES_HPP
#define S4R_INSTALLATIONTABLES_HPP

#include "msvc6.h"
#include "game/SConfigFileEntry.hpp"
#include "game/SGfxFileEntry.hpp"

namespace game {

struct InstallationTables {
    /* 0x5DB980: the Config\<name>.cfg entries; the table ends with a null name */
    static const SConfigFileEntry *ConfigFiles() { return reinterpret_cast<const SConfigFileEntry *>(EXE_ADDRESS(0x005DB980)); }
    /* 0x5DBA40: the Gfx\<index>.gfx entries; the table ends with a negative number */
    static const SGfxFileEntry *GfxFiles() { return reinterpret_cast<const SGfxFileEntry *>(EXE_ADDRESS(0x005DBA40)); }
};

} /* namespace game */

#endif
