/* ViewRecordTable.hpp - a table of records of 199 dwords (796 bytes), 84 records per group (guess from 0x425850: the table
 * is only read there). The table is the object the caller passes as this; its layout beyond the records is not known. */
#ifndef S4E_VIEWS_VIEWRECORDTABLE_HPP
#define S4E_VIEWS_VIEWRECORDTABLE_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace views {

class ViewRecordTable {
public:
    /* 0x425850 (thiscall, three stack arguments: destination, group, member; ret 0xC). Copies the record member + 84 * group
     * (199 dwords) from the table to the destination. The listing takes group from its second argument and member from its
     * third. */
    void CopyRecord(uint32_t *destination, int32_t group, int32_t member);
};

/* 0x425850 hook entry of ViewRecordTable::CopyRecord */
void CC_THISCALL S4R_ViewRecordTable_CopyRecord(ViewRecordTable *self, uint32_t *destination, int32_t group, int32_t member);

} // namespace views
} // namespace editor

#endif
