/* game/InstallationTables.cpp - the two file tables of the installation check (0x5DB980 and 0x5DBA40 in the exe). The rows are
 * copied from the exe into the generated includes (a pefile script); each table keeps its terminator row, which its readers
 * stop at. The accessors return the arrays, so no caller depends on the exe's address. */
#include "game/InstallationTables.hpp"
#include "game/SConfigFileEntry.hpp"
#include "game/SGfxFileEntry.hpp"

namespace game {

namespace {
#include "game/InstallationConfigFiles.inc"
#include "game/InstallationGfxFiles.inc"
} /* namespace */

/* 0x5DB980: the Config\<name>.cfg entries; the table ends with a null name */
const SConfigFileEntry *InstallationTables::ConfigFiles()
{
    return kConfigFileEntries;
}

/* 0x5DBA40: the Gfx\<index>.gfx entries; the table ends with a negative number */
const SGfxFileEntry *InstallationTables::GfxFiles()
{
    return kGfxFileEntries;
}

} /* namespace game */
