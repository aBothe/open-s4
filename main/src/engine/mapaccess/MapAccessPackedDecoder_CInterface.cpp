/*
 * MapAccessPackedDecoder_CInterface.cpp - the cdecl wrapper of MapAccessPackedDecoder::Decode (0x19C030F0, cdecl: self, dst,
 * destinationLeft, in, inLeft; ret 0). The listing pushes the four arguments in the order of Decode, loads self into ecx and
 * calls Decode (0x19C053A0); the eax of Decode (0 or 1 in the whole register) is returned unchanged.
 */
#include "msvc6.h"
#include "engine/mapaccess/MapAccessPackedDecoder.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C030F0 (cdecl, five arguments: self, dst, destinationLeft, in, inLeft; ret 0; returns 1 or 0 in eax) */
uint32_t CC_CDECL S4R_MapAccessPackedDecoder_DecodeCInterface(MapAccessPackedDecoder *self, uint8_t *dst, int32_t *destinationLeft,
                                                              const uint8_t *in, int32_t *inLeft)
{
    const uint32_t decoded = self->Decode(dst, destinationLeft, in, inLeft) ? 1u : 0u;
    S4R_NO_TAIL_JUMP();
    return decoded;
}

} /* namespace mapaccess */
} /* namespace engine */
