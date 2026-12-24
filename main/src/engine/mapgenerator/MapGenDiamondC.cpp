/*
 * MapGenDiamondC.cpp - the constructor of MapGenDiamondC (0x1A8065D0).
 */
#include "engine/mapgenerator/MapGenDiamondC.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A8065D0 (thiscall, ret 0x1C): call 0x1A802B40 with the seven arguments, then mov [esi],0x1A8080DC; returns this */
MapGenDiamondC *MapGenDiamondC::Construct(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, WordGrid *a7)
{
    MapGenDiamondB::Construct(a1, a2, a3, a4, a5, a6, a7);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A8080DCu));
    return this;
}

} /* namespace mapgenerator */
} /* namespace engine */

engine::mapgenerator::MapGenDiamondC *CC_THISCALL MapGenHook_MapGenDiamondC_Construct(engine::mapgenerator::MapGenDiamondC *self,
    int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, engine::mapgenerator::WordGrid *a7)
{
    return self->Construct(a1, a2, a3, a4, a5, a6, a7);
}
