/* game/InstallationTables.hpp - the installation check's tables of files (read by InstallationCheck.cpp). The struct is new:
 * no class owns the two addresses. Holds only static accessors. */
#ifndef S4R_INSTALLATIONTABLES_HPP
#define S4R_INSTALLATIONTABLES_HPP

#include "msvc6.h"
#include "game/SConfigFileEntry.hpp"
#include "game/SGfxFileEntry.hpp"

namespace game {

struct InstallationTables {
    /* the Config\<name>.cfg entries (0x5DB980 in the exe); the table ends with a null name. Defined in InstallationTables.cpp */
    static const SConfigFileEntry *ConfigFiles();
    /* the Gfx\<index>.gfx entries (0x5DBA40 in the exe); the table ends with a negative number. Defined in InstallationTables.cpp */
    static const SGfxFileEntry *GfxFiles();
};

} /* namespace game */

#endif
