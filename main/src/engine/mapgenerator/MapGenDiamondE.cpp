/*
 * MapGenDiamondE.cpp - the constructor of MapGenDiamondE (0x1A8067C0).
 */
#include "engine/mapgenerator/MapGenDiamondE.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A8067C0 (thiscall, ret 0x2C): the base constructor gets (a1, a2, a3, a4, a8, a9, a10, a11); after it the vtable
 * 0x1A8080E8 and the three stored arguments a5, a6 and a7 (from the stack after the call). */
MapGenDiamondE *MapGenDiamondE::Construct(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, int32_t a7,
                                          int32_t a8, int32_t a9, int32_t a10, WordGrid *a11)
{
    MapGenDiamond::Construct(a1, a2, a3, a4, a8, a9, a10, a11);
    Value2C = a5;
    Value30 = a6;
    Value34 = a7;
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A8080E8u));
    return this;
}

} /* namespace mapgenerator */
} /* namespace engine */

engine::mapgenerator::MapGenDiamondE *CC_THISCALL MapGenHook_MapGenDiamondE_Construct(engine::mapgenerator::MapGenDiamondE *self,
    int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, int32_t a7,
    int32_t a8, int32_t a9, int32_t a10, engine::mapgenerator::WordGrid *a11)
{
    return self->Construct(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
}
