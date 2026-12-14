/* game/RecordListRelease.hpp - 0x462CA0 (thiscall, no arguments; ret 0): releases the flagged records of a list of 16-byte
   records and empties the list. */
#ifndef S4R_RECORDLISTRELEASE_HPP
#define S4R_RECORDLISTRELEASE_HPP

#include "msvc6.h"

namespace game {
/* 0x462CA0: the list is the record array from the pointer at +0xB4 (begin) to the pointer at +0xB8 (end). Each record is
   0x10 bytes: a byte flag at +4 and an id dword at +8. Every flagged record's id is released through CObjectManager::ReleaseId
   (0x455550). Then end := begin. The original's compaction loop after the walk is unreachable (its compare is against the same
   value), so it is not written. */
void ReleaseFlaggedRecords(void *self);
}

void CC_THISCALL S4R_ReleaseFlaggedRecords(void *self);

#endif
