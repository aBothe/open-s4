/* ObjectRecordListRelease.hpp - 0x431990: the release of the records of an ObjectRecordList (the first field, records, is
 * freed; count and capacity are left as they are). Not a member: ObjectRecordList.hpp is shared with the original code. */
#ifndef EDITOR_OBJECTS_OBJECTRECORDLISTRELEASE_HPP
#define EDITOR_OBJECTS_OBJECTRECORDLISTRELEASE_HPP

#include "objects/ObjectRecordList.hpp"

namespace editor {
namespace objects {

/* 0x431990 (thiscall, no arguments; ret 0): frees records (+0) through the game's free wrapper 0x44452E (cdecl). No caller
 * reads eax, so the replacement returns nothing. */
void CC_THISCALL S4R_ObjectRecordList_ReleaseRecords(ObjectRecordList *self);

} // namespace objects
} // namespace editor

#endif
