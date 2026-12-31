/* WorldGlobals.hpp - the globals of S4Editor.exe read or written by the functions of src\world\ (0x418000-0x423FFF).
 * They stay in the exe while original code uses them (Original.hpp). Names are guesses from the functions that use them. */
#ifndef S4E_WORLD_WORLDGLOBALS_HPP
#define S4E_WORLD_WORLDGLOBALS_HPP

#include <stdint.h>

#include "Original.hpp"

namespace editor {
namespace world {

/* 0x48DB1C: pointer to a table of dwords; the byte at +1 of entry i is read (guess: a per-index flag table). */
inline uint8_t *ByteTableBase() { return OriginalGlobal<uint8_t *>(0x48DB1C); }

/* 0x46CB2C: signed word, the index used when a record index argument is negative (guess: the current record). */
inline int16_t CurrentRecordIndexWord() { return OriginalGlobal<int16_t>(0x46CB2C); }

/* 0x485248: cursor (an address) of the word list scan (guess: list iteration position). */
inline uintptr_t &WordListCursor() { return OriginalGlobal<uintptr_t>(0x485248); }

/* 0x485252: the last word the word list scan read. */
inline uint16_t &WordListLastWord() { return OriginalGlobal<uint16_t>(0x485252); }

/* 0x48DAF4 and 0x48DAFC: pointers to two objects whose release is deferred (guess: pending objects; their class is not
 * known, the release calls virtual slot 0 of each). */
inline void *PendingObjectFirst() { return OriginalGlobal<void *>(0x48DAF4); }
inline void *PendingObjectSecond() { return OriginalGlobal<void *>(0x48DAFC); }

} // namespace world
} // namespace editor

#endif
