/*
 * MapAccessCompressor.hpp - engine::mapaccess::MapAccessCompressor, the 0x18-byte compressor object of MapAccess.dll (image base
 * 0x19C00000). The exports 0x19C03060 (new), 0x19C03090 (compress: out, in, size)
 * and 0x19C030B0 (delete) are its C interface; it is a different object from io::PackedDecoder (0x98 bytes, the exe's copy).
 *   +0x00 window:      0x10000 bytes; the last 0x100 bytes are zero (set by Construct)
 *   +0x04 position:    0 after Construct (guess: the window position)
 *   +0x08 model:       MapAccessModel (12 bytes)
 *   +0x14 fillWords:   0x10000 bytes of 0xFFFF words (guess: a second window, all ones at the start)
 * Rebuilt: 0x19C03060 (New), 0x19C039C0 (Construct), 0x19C03A50 (Destruct), 0x19C030B0 (Delete), 0x19C03080
 * (ScratchBufferSize) and 0x19C03AD0 (Compress, the packer; the SEH frame is not reproduced: the body has no C++ object
 * with a destructor and nothing in it throws). The constructor's SEH frame and the destructor's frame are not reproduced
 * (see MapAccessModel.hpp).
 * Rebuilt too: 0x19C03090 (CompressCInterface, the C interface that forwards to Compress by address).
 * Not rebuilt: 0x19C03130 (a constructor of an object of the unlisted function at 0x19C02630).
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSCOMPRESSOR_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSCOMPRESSOR_HPP

#include "msvc6.h"
#include "engine/mapaccess/MapAccessModel.hpp"

namespace engine {
namespace mapaccess {

class MapAccessCompressor {
public:
    /* the two windows (the listing's 0x10000) and the object's size */
    static constexpr unsigned kWindowBytes = 0x10000;
    /* the window's tail that Construct zeroes (0x40 dwords at window + 0xFF00) */
    static constexpr unsigned kZeroedTailOffset = 0xFF00;
    static constexpr unsigned kZeroedTailBytes = 0x100;
    /* the size of the object (operator new(0x18) in New) */
    static constexpr unsigned kObjectBytes = 0x18;

    uint8_t *window;            /* +0x00 */
    uint32_t position;          /* +0x04 */
    MapAccessModel model;       /* +0x08 */
    uint16_t *fillWords;        /* +0x14 */

    /* 0x19C039C0 (thiscall, no arguments; ret 0; returns this): window = operator new(0x10000) with its last 0x100 bytes zeroed,
       position = 0, model.Construct(), fillWords = operator new(0x10000) with every word 0xFFFF */
    MapAccessCompressor *Construct();

    /* 0x19C03A50 (thiscall, no arguments; ret 0): operator delete of fillWords, model.Destruct(), operator delete of window */
    void Destruct();

    /* 0x19C03060 (cdecl, no arguments; ret 0): operator new(0x18); when it returned a block, Construct on it; else null */
    static MapAccessCompressor *New();

    /* 0x19C030B0 (cdecl, one argument; ret 0): when self is not null, Destruct, then operator delete(self) */
    static void Delete(MapAccessCompressor *self);

    /* 0x19C03080 (cdecl, one argument bytes; ret 0; returns bytes + bytes / 2 + 0x20). The size of a scratch buffer for
       `bytes` of data (guess: the room the unpacker needs; its caller is UnpackInPlace). */
    static uint32_t ScratchBufferSize(uint32_t bytes);

    /* 0x19C03AD0 (thiscall, three arguments: out, in, size; ret 0xC). Packs size bytes of in into out with the hash
       match finder over the 64 KB window and the packed encoder; returns the number of bytes written (the encoder's
       Finish). The output must hold the packed data (the caller's buffer). Defined in MapAccessCompressor_Compress.cpp. */
    int32_t Compress(uint8_t *out, const uint8_t *in, uint32_t size);
};

static_assert(sizeof(MapAccessCompressor) == 0x18, "MapAccessCompressor is 0x18 bytes");
static_assert(offsetof(MapAccessCompressor, window) == 0x00, "MapAccessCompressor::window");
static_assert(offsetof(MapAccessCompressor, position) == 0x04, "MapAccessCompressor::position");
static_assert(offsetof(MapAccessCompressor, model) == 0x08, "MapAccessCompressor::model");
static_assert(offsetof(MapAccessCompressor, fillWords) == 0x14, "MapAccessCompressor::fillWords");

/* hook entry points (original addresses in the comments) */
MapAccessCompressor *CC_THISCALL S4R_MapAccessCompressor_Construct(MapAccessCompressor *self);   /* 0x19C039C0 (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessCompressor_Destruct(MapAccessCompressor *self);                 /* 0x19C03A50 (thiscall, ret 0) */
MapAccessCompressor *CC_CDECL S4R_MapAccessCompressor_New();                                  /* 0x19C03060 (cdecl, ret 0) */
void CC_CDECL S4R_MapAccessCompressor_Delete(MapAccessCompressor *self);                      /* 0x19C030B0 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_MapAccessCompressor_ScratchBufferSize(uint32_t bytes);               /* 0x19C03080 (cdecl, ret 0) */
int32_t CC_THISCALL S4R_MapAccessCompressor_Compress(MapAccessCompressor *self, uint8_t *out, const uint8_t *in, uint32_t size); /* 0x19C03AD0 (thiscall, ret 0xC) */
int32_t CC_CDECL S4R_MapAccessCompressor_CompressCInterface(MapAccessCompressor *self, uint8_t *out, const uint8_t *in, uint32_t size); /* 0x19C03090 (cdecl, ret 0) */

} /* namespace mapaccess */
} /* namespace engine */

#endif
