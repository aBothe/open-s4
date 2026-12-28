/*
 * MapAccessDecoder.hpp - engine::mapaccess::MapAccessDecoder, the 0x18-byte decoder object of MapAccess.dll (image base
 * 0x19C00000). The name is a guess from the layout; it is a different object from io::PackedDecoder (0x98 bytes, the exe's copy).
 *   +0x00 window:      0x10000 bytes; the last 0x100 bytes are zero (set by Construct)
 *   +0x04 position:    0 after Construct (guess: the window position)
 *   +0x08 model:       MapAccessModel (12 bytes)
 *   +0x14 fillWords:   0x10000 bytes of 0xFFFF words (guess: a second window, all ones at the start)
 * Rebuilt: 0x19C03060 (New), 0x19C039C0 (Construct), 0x19C03A50 (Destruct), 0x19C030B0 (Delete) and 0x19C03080
 * (ScratchBufferSize). The constructor's SEH frame and the destructor's frame are not reproduced (see MapAccessModel.hpp).
 * Not rebuilt: 0x19C03090 (forwards to 0x19C03AD0, which is not rebuilt yet), 0x19C030F0 and 0x19C03130.
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSDECODER_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSDECODER_HPP

#include "msvc6.h"
#include "engine/mapaccess/MapAccessModel.hpp"

namespace engine {
namespace mapaccess {

class MapAccessDecoder {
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
    MapAccessDecoder *Construct();

    /* 0x19C03A50 (thiscall, no arguments; ret 0): operator delete of fillWords, model.Destruct(), operator delete of window */
    void Destruct();

    /* 0x19C03060 (cdecl, no arguments; ret 0): operator new(0x18); when it returned a block, Construct on it; else null */
    static MapAccessDecoder *New();

    /* 0x19C030B0 (cdecl, one argument; ret 0): when self is not null, Destruct, then operator delete(self) */
    static void Delete(MapAccessDecoder *self);

    /* 0x19C03080 (cdecl, one argument bytes; ret 0; returns bytes + bytes / 2 + 0x20). The size of a scratch buffer for
       `bytes` of data (guess: the room the unpacker needs; its caller is UnpackInPlace). */
    static uint32_t ScratchBufferSize(uint32_t bytes);
};

static_assert(sizeof(MapAccessDecoder) == 0x18, "MapAccessDecoder is 0x18 bytes");
static_assert(offsetof(MapAccessDecoder, window) == 0x00, "MapAccessDecoder::window");
static_assert(offsetof(MapAccessDecoder, position) == 0x04, "MapAccessDecoder::position");
static_assert(offsetof(MapAccessDecoder, model) == 0x08, "MapAccessDecoder::model");
static_assert(offsetof(MapAccessDecoder, fillWords) == 0x14, "MapAccessDecoder::fillWords");

/* hook entry points (original addresses in the comments) */
MapAccessDecoder *CC_THISCALL S4R_MapAccessDecoder_Construct(MapAccessDecoder *self);   /* 0x19C039C0 (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessDecoder_Destruct(MapAccessDecoder *self);                 /* 0x19C03A50 (thiscall, ret 0) */
MapAccessDecoder *CC_CDECL S4R_MapAccessDecoder_New();                                  /* 0x19C03060 (cdecl, ret 0) */
void CC_CDECL S4R_MapAccessDecoder_Delete(MapAccessDecoder *self);                      /* 0x19C030B0 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_MapAccessDecoder_ScratchBufferSize(uint32_t bytes);               /* 0x19C03080 (cdecl, ret 0) */

} /* namespace mapaccess */
} /* namespace engine */

#endif
