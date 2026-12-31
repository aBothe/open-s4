/* InfoNameEntry.cpp - see InfoNameEntry.hpp. The searches are inlined in the start handlers 0x432E10 and 0x433130. */
#include "xml/InfoNameEntry.hpp"

#include <string.h>

#include "Original.hpp"

namespace editor {
namespace xml {

namespace {

const InfoNameEntry *Table(uintptr_t address) { return &OriginalGlobal<const InfoNameEntry>(address); }

constexpr uintptr_t kBuildingNames = 0x445C40;
constexpr uintptr_t kObjectNames = 0x446818;
constexpr uintptr_t kBuildingValues = 0x448580;
constexpr uintptr_t kObjectValues = 0x449158;

} // namespace

const char *InfoNameEntry::BuildingName(int32_t id) { return Table(kBuildingNames)[id].name; }

const char *InfoNameEntry::ObjectName(int32_t id) { return Table(kObjectNames)[id].name; }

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
    return Find(Table(kBuildingValues), "BUILDING_NO_BUILDING_BUILD", name);
}

int32_t InfoNameEntry::ObjectValue(const char *name)
{
    return Find(Table(kObjectValues), "OBJECT_NO_OBJECT_NOTHING", name);
}

} // namespace xml
} // namespace editor
