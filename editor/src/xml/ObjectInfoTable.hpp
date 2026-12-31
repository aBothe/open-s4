/* ObjectInfoTable.hpp - the layout of the object that objectInfo.xml is read into (0x494 bytes, the pointer at
 * 0x48DB08). It is the object of info::ObjectInfoCatalog, whose class knows only the reset 0x4255A0. */
#ifndef S4E_XML_OBJECT_INFO_TABLE_HPP
#define S4E_XML_OBJECT_INFO_TABLE_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "xml/ObjectInfoEntry.hpp"

namespace editor {
namespace xml {

class ObjectInfoTable {
public:
    static constexpr int32_t kObjectCount = 0x123; /* the ids the reader accepts */
    static constexpr int32_t kSlotCount = 0x124;   /* the arrays hold one more */

    /* 0x4255D0 (thiscall, no arguments; ret; returns al): reads GameData\objectInfo.xml. Entries the file does not list
     * are left as they are. */
    bool Load();

    ObjectInfoEntry entries[kSlotCount]; /* by object id */
    uint8_t isListed[kSlotCount];        /* +0x36C */
    int32_t version;                       /* +0x490, ObjectXMLVersion */
};

static_assert(offsetof(ObjectInfoTable, isListed) == 0x36C, "ObjectInfoTable::isListed");
static_assert(offsetof(ObjectInfoTable, version) == 0x490, "ObjectInfoTable::version");
static_assert(sizeof(ObjectInfoTable) == 0x494, "ObjectInfoTable is 0x494 bytes");

/* hook entry of ObjectInfoTable::Load */
bool CC_THISCALL S4R_ObjectInfoTable_Load(ObjectInfoTable *self);

} // namespace xml
} // namespace editor

#endif
