/*
 * MapAccessCompressor.cpp - the compressor object of MapAccess.dll (engine::mapaccess::MapAccessCompressor): its factory, constructor,
 * destructor, the delete wrapper and the scratch size. Listings: 0x19C03060, 0x19C039C0, 0x19C03A50, 0x19C030B0, 0x19C03080.
 */
#include "msvc6.h"
#include "engine/mapaccess/MapAccessMemory.hpp"
#include "engine/mapaccess/MapAccessModel.hpp"
#include "engine/mapaccess/MapAccessCompressor.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C03060 (cdecl, ret 0): the block of 0x18 bytes, then the constructor (the listing jumps to 0x19C039C0 with ecx = block) */
MapAccessCompressor *MapAccessCompressor::New()
{
    void *block = AllocateOperatorNew(kObjectBytes);
    if (block == nullptr)
        return nullptr;
    return static_cast<MapAccessCompressor *>(block)->Construct();
}

/* 0x19C039C0 (thiscall, ret 0; returns this). The listing: window = operator new(0x10000); [window + 0xFF00 .. +0x10000) = 0
   (rep stosd of 0x40 dwords); position = 0; model.Construct() on this + 8; fillWords = operator new(0x10000), every word 0xFFFF
   (the listing's loop writes the words at offsets 0, 2 .. 0xFFFE). */
MapAccessCompressor *MapAccessCompressor::Construct()
{
    window = static_cast<uint8_t *>(AllocateOperatorNew(kWindowBytes));
    __builtin_memset(window + kZeroedTailOffset, 0, kZeroedTailBytes);
    position = 0;
    model.Construct();
    fillWords = static_cast<uint16_t *>(AllocateOperatorNew(kWindowBytes));
    for (unsigned index = 0; index < kWindowBytes / 2; index++)
        fillWords[index] = 0xFFFF;
    return this;
}

/* 0x19C03A50 (thiscall, ret 0; the listing's eax is not a result). The listing: operator delete(fillWords), model.Destruct(),
   operator delete(window) */
void MapAccessCompressor::Destruct()
{
    FreeOperatorDelete(fillWords);
    model.Destruct();
    FreeOperatorDelete(window);
}

/* 0x19C030B0 (cdecl, one argument; ret 0): the listing calls Destruct (ecx = self) and operator delete(self) when self is not null */
void MapAccessCompressor::Delete(MapAccessCompressor *self)
{
    if (self != nullptr) {
        self->Destruct();
        FreeOperatorDelete(self);
    }
}

/* 0x19C03080 (cdecl, one argument; ret 0): eax = bytes + (bytes >> 1) + 0x20 (unsigned) */
uint32_t MapAccessCompressor::ScratchBufferSize(uint32_t bytes)
{
    return bytes + (bytes >> 1) + 0x20;
}

/* hook entry points */

/* 0x19C039C0: MapAccessCompressor::Construct (thiscall, ret 0; returns this) */
MapAccessCompressor *CC_THISCALL S4R_MapAccessCompressor_Construct(MapAccessCompressor *self)
{
    MapAccessCompressor *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19C03A50: MapAccessCompressor::Destruct (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessCompressor_Destruct(MapAccessCompressor *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

/* 0x19C03060: MapAccessCompressor::New (cdecl, ret 0) */
MapAccessCompressor *CC_CDECL S4R_MapAccessCompressor_New()
{
    MapAccessCompressor *result = MapAccessCompressor::New();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19C030B0: MapAccessCompressor::Delete (cdecl, ret 0) */
void CC_CDECL S4R_MapAccessCompressor_Delete(MapAccessCompressor *self)
{
    MapAccessCompressor::Delete(self);
    S4R_NO_TAIL_JUMP();
}

/* 0x19C03080: MapAccessCompressor::ScratchBufferSize (cdecl, ret 0) */
uint32_t CC_CDECL S4R_MapAccessCompressor_ScratchBufferSize(uint32_t bytes)
{
    const uint32_t size = MapAccessCompressor::ScratchBufferSize(bytes);
    S4R_NO_TAIL_JUMP();
    return size;
}

} /* namespace mapaccess */
} /* namespace engine */
