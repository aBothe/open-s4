/* files/PackedDecoderMembers.hpp - the constructor and the destructor of io::PackedDecoder as the thiscall entry points of
 * S4Editor.exe: 0x4325A0 is the constructor (S4_Main.exe 0x5A0C10, returns this in eax), 0x432610 the destructor
 * (S4_Main.exe 0x5A0C80, no result). Both members are common's (io/PackedDecoder.cpp); these functions give them an address. */
#ifndef S4E_PACKEDDECODERMEMBERS_HPP
#define S4E_PACKEDDECODERMEMBERS_HPP

#include "msvc6.h"
#include "io/PackedDecoder.hpp"

namespace editor {

/* 0x4325A0 (thiscall, no argument; returns this in eax): PackedDecoder::Construct, then this */
io::PackedDecoder *CC_THISCALL PackedDecoderConstruct(io::PackedDecoder *self);

/* 0x432610 (thiscall, no argument; no result): PackedDecoder::Destruct */
void CC_THISCALL PackedDecoderDestruct(io::PackedDecoder *self);

} // namespace editor

#endif
