/* ObjectRecordListRelease.cpp - 0x431990 (thiscall, ret 0): mov eax, [ecx]; push eax; call 0x44452E; pop ecx; ret.
 * The call is the game's free wrapper (cdecl, one argument), used the same way as in CellWordGrid.cpp. */
#include "objects/ObjectRecordListRelease.hpp"

#include <stdlib.h>

#include "Original.hpp"

namespace editor {
namespace objects {

void CC_THISCALL S4R_ObjectRecordList_ReleaseRecords(ObjectRecordList *self) {
    free(self->records);
}

} // namespace objects
} // namespace editor
