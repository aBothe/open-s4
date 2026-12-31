/* InfoNameEntry.hpp - one pair of a game value and its name in the info XML files, and the editor's four tables of them
 * (constant data of S4Editor.exe). */
#ifndef S4E_XML_INFO_NAME_ENTRY_HPP
#define S4E_XML_INFO_NAME_ENTRY_HPP

#include <stdint.h>

namespace editor {
namespace xml {

struct InfoNameEntry {
    int32_t value;
    const char *name;

    /* indexed by the building or object id: the name to write into a path */
    static const char *BuildingName(int32_t id);
    static const char *ObjectName(int32_t id);
    /* searched by name, up to and including the table's last entry: the value, or -1 when the name is unknown */
    static int32_t BuildingValue(const char *name);
    static int32_t ObjectValue(const char *name);

private:
    static int32_t Find(const InfoNameEntry *table, const char *lastName, const char *name);
};

static_assert(sizeof(InfoNameEntry) == 8, "InfoNameEntry is 8 bytes");

} // namespace xml
} // namespace editor

#endif
