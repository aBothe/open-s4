/*
 * MapAccessCompressor_CInterface.cpp - the C interface of MapAccessCompressor::Compress (0x19C03090, cdecl: self, out, in,
 * size; ret 0). The listing pushes size, in and out and loads self into ecx, then calls Compress (0x19C03AD0) and returns its
 * eax unchanged. Its listed caller is 0x19C023D0 (UnpackInPlace, hooked), which the port does not route through it.
 */
#include "msvc6.h"
#include "engine/mapaccess/MapAccessCompressor.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C03090 (cdecl, four arguments: self, out, in, size; ret 0; returns the count of Compress in eax) */
int32_t CC_CDECL S4R_MapAccessCompressor_CompressCInterface(MapAccessCompressor *self, uint8_t *out, const uint8_t *in, uint32_t size)
{
    const int32_t written = self->Compress(out, in, size);
    S4R_NO_TAIL_JUMP();
    return written;
}

} /* namespace mapaccess */
} /* namespace engine */
