/*
 * MapGenRecord.cpp - the constructor of MapGenRecord (0x1A8069D0).
 */
#include "engine/mapgenerator/MapGenRecord.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A8069D0 (thiscall, ret 8):
 *   mov dl,[esp+8]; mov eax,ecx; mov ecx,[esp+4]; mov [eax+0x18],ecx; xor ecx,ecx; mov [eax+0x1C],dl;
 *   mov [eax],ecx; mov [eax+4],ecx; mov [eax+8],ecx; mov [eax+0xC],ecx; mov [eax+0x10],ecx; mov [eax+0x14],ecx; ret 8 */
MapGenRecord *MapGenRecord::Construct(int32_t key, uint8_t kind)
{
    for (int32_t &word : Words)
        word = 0;
    Key  = key;
    Kind = kind;
    return this;
}

} /* namespace mapgenerator */
} /* namespace engine */

engine::mapgenerator::MapGenRecord *CC_THISCALL MapGenHook_MapGenRecord_Construct(engine::mapgenerator::MapGenRecord *self, int32_t key, uint8_t kind)
{
    return self->Construct(key, kind);
}
