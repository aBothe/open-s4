/* InfoNameEntry.cpp - see InfoNameEntry.hpp. The searches are inlined in the start handlers 0x432E10 and 0x433130. */
#include "xml/InfoNameEntry.hpp"

#include <string.h>


namespace editor {
namespace xml {

namespace {

/* the four tables of S4Editor.exe (0x445C40, 0x446818, 0x448580, 0x449158), copied with their names by
 * editor\tools\copy_exe_data.py; each ends with the entry whose name is the searched last name */
#include "xml/InfoNameEntryTablesInitial.inc"

} // namespace

const char *InfoNameEntry::BuildingName(int32_t id) { return kBuildingNames[id].name; }

const char *InfoNameEntry::ObjectName(int32_t id) { return kObjectNames[id].name; }

int32_t InfoNameEntry::Find(const InfoNameEntry *table, const char *lastName, const char *name)
{
    int32_t index = 0;
    while (strcmp(name, table[index].name) != 0) {
        if (strcmp(table[index].name, lastName) == 0)
            return -1;
        ++index;
    }
    return table[index].value;
}

int32_t InfoNameEntry::BuildingValue(const char *name)
{
    return Find(kBuildingValues, "BUILDING_NO_BUILDING_BUILD", name);
}

int32_t InfoNameEntry::ObjectValue(const char *name)
{
    return Find(kObjectValues, "OBJECT_NO_OBJECT_NOTHING", name);
}

} // namespace xml
} // namespace editor
