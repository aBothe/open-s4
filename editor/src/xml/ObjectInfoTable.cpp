/* ObjectInfoTable.cpp - see ObjectInfoTable.hpp. */
#include "xml/ObjectInfoTable.hpp"

#include <stdio.h>
#include <stdlib.h>

#include "xml/InfoNameEntry.hpp"
#include "xml/InfoQuery.hpp"
#include "xml/InfoXmlReader.hpp"
#include "util/BoundedText.hpp"

namespace editor {
namespace xml {

namespace {

constexpr int32_t kValuesPerObject = 3;

} // namespace

/* 0x4255D0 */
bool ObjectInfoTable::Load()
{
    InfoXmlReader reader("GameData\\objectInfo.xml");
    if (!reader.IsOpen())
        return false;

    int32_t ids[kObjectCount];
    version = reader.ReadObjectList(ids);
    if (version == 0)
        return false;

    InfoQuery *const queries = static_cast<InfoQuery *>(
        ::operator new(kObjectCount * kValuesPerObject * sizeof(InfoQuery)));
    if (queries == nullptr)
        return false;

    int32_t count = 0;
    for (int32_t id : ids) {
        if (id == -1)
            continue;
        const char *const name = InfoNameEntry::ObjectName(id);
        util::FormatText(queries[count++].path, "objectlist/object=%s/blocking", name);
        util::FormatText(queries[count++].path, "objectlist/object=%s/building", name);
        util::FormatText(queries[count++].path, "objectlist/object=%s/repellent", name);
    }

    const bool found = reader.ReadValues(queries, count);
    if (found) {
        const InfoQuery *query = queries;
        for (int32_t id : ids) {
            if (id == -1)
                continue;
            entries[id].blocking = static_cast<uint8_t>(atoi(query++->value));
            entries[id].building = static_cast<uint8_t>(atoi(query++->value));
            entries[id].repellent = static_cast<uint8_t>(atoi(query++->value));
            isListed[id] = 1;
        }
    }
    ::operator delete(queries);
    return found;
}

bool CC_THISCALL S4R_ObjectInfoTable_Load(ObjectInfoTable *self) { return self->Load(); }

} // namespace xml
} // namespace editor
