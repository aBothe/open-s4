/* RandomMapSetupChunks.hpp - the two loaders of the random map setup's chunks in a map file: the players chunk (slots) and
 * the teams chunk (one row). Both take the chunk header by value (6 dwords on the stack), so the replacements keep the
 * original's convention: thiscall on the setup in ecx, ret 0x20. They read through ReadFile and unpack with
 * tools::ChunkCodec::Decode (0x410E30), as the original does. */
#ifndef S4E_MAPSUPPORT_RANDOMMAPSETUPCHUNKS_HPP
#define S4E_MAPSUPPORT_RANDOMMAPSETUPCHUNKS_HPP

#include <stdint.h>

#include "mapsupport/RandomMapSetup.hpp"
#include "msvc6.h"
#include "tools/ChunkHeader.hpp"

namespace editor {
namespace mapsupport {

/* 0x424D40 (thiscall, ret 0x20; returns ReadFile's BOOL in eax): stores header.count as the slot count, reads storedSize
 * bytes into buffer, unpacks them to decodedSize bytes and copies slotCount slots of 45 bytes into Slots. */
int32_t CC_THISCALL S4R_RandomMapSetup_ReadSlots(RandomMapSetup *self, uint8_t *buffer, HANDLE file, tools::ChunkHeader header);

/* 0x424E10 (thiscall, ret 0x20; returns 0 without reading when the row (header.secondary, the high word of the first
 * dword) is 10 or more, else ReadFile's BOOL): reads and unpacks the chunk, copies the 33-byte row name and the cells of
 * the row (2 * slot count bytes after the name), and raises the row count to row + 1 when it is lower. */
int32_t CC_THISCALL S4R_RandomMapSetup_ReadRow(RandomMapSetup *self, uint8_t *buffer, HANDLE file, tools::ChunkHeader header);

} // namespace mapsupport
} // namespace editor

#endif
