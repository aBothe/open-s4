/* WorldRecords.hpp - lookups in the record table of S4Editor.exe at 0x44F0C6 (records of 56 bytes: a key word at the start,
 * the value word at +2; the kind 0x1F5 is the one the first lookup counts) and in the word lists at 0x4576FC (32 bytes
 * per list, ended by the word 0xFFFF). Free functions: no class owns these tables yet. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

/* 0x4182B0 (cdecl, one argument: the ordinal; ret; returns eax). Walks the records whose key is 0x1F5 and returns the
 * value word of the one at position `ordinal` among them (counted from 0), zero-extended. Returns 0 when the table
 * has no such record. The argument is compared as unsigned. */
int32_t CC_CDECL S4R_RecordValueOfOrdinal(int32_t ordinal);

/* 0x420420 (cdecl, two arguments: kind, index; ret; returns eax). Only the kinds 0x1F5, 1, 0x190 and 0x3E8..0x3EC are
 * accepted; any other kind returns 0. A negative index is replaced by the word of global 0x46CB2C. Returns the value word
 * of record `index` (56 bytes each, zero-extended). */
int32_t CC_CDECL S4R_RecordValueOfKind(int32_t kind, int32_t index);

/* the first word of word list `listIndex` (0xFFFF when the list is unused); the lists are copied from 0x4576FC */
uint16_t WordListFirstWord(uint32_t listIndex);

/* 0x41F1A0 (cdecl, two arguments: list index, wanted word; ret; returns eax). Returns 1 when the list index equals the
 * wanted word or the wanted word is -1, else scans the list at 0x4576FC + 32 * listIndex for the wanted word (compared
 * as a signed word) up to its 0xFFFF end, and returns 1 if found and 0 otherwise. The scan leaves its cursor and last
 * word in globals 0x485248 and 0x485252; the list index is not checked. */
int32_t CC_CDECL S4R_ListContainsWord(int32_t listIndex, int32_t wanted);

} // namespace world
} // namespace editor
