/* ObjectGlobals.hpp - the editor's globals of the object code that the ported functions read or write. They stay in
 * S4Editor.exe's memory while original code uses them too (Original.hpp). The map width is mapsupport::MapWidth(). */
#ifndef EDITOR_OBJECTS_OBJECTGLOBALS_HPP
#define EDITOR_OBJECTS_OBJECTGLOBALS_HPP

#include <stdint.h>

#include "Original.hpp"

namespace editor {
namespace objects {

/* 0x48DB28: one word per map cell (index y * MapWidth + x), written by ObjectRecordList::StampRecordCells. The owner
 * is a guess: a grid next to the minimap words of 0x48DB24. */
inline uint16_t *&RecordStampWords() { return OriginalGlobal<uint16_t *>(0x48DB28); }

} // namespace objects
} // namespace editor

#endif
