/*
 * MapGenScanState.cpp - the constructor of MapGenScanState (0x1A801D70).
 */
#include "engine/mapgenerator/MapGenScanState.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A801D70 (thiscall, ret 4):
 *   mov eax,[esp+4]; push esi; mov esi,ecx; push eax; call 0x1A802A40 (MapGenGrid::Allocate on this);
 *   mov eax,1; or ecx,-1; xor edx,edx;
 *   [+0x1C]=[+0x20]=[+0x24]=[+0x44]=[+0x48]=[+0x4C]=eax (1); [+0x14]=[+0x2C..+0x3C]=ecx (-1);
 *   [+0x18]=[+0x28]=[+0x40]=[+0x50]=edx (0); mov eax,esi; pop esi; ret 4 */
MapGenScanState *MapGenScanState::Construct(int32_t side)
{
    Grid.Allocate(side);
    Value1C = 1;
    Value20 = 1;
    Value24 = 1;
    Value44 = 1;
    Value48 = 1;
    Value4C = 1;
    Value14 = -1;
    Value18 = 0;
    Value28 = 0;
    Value2C = -1;
    Value30 = -1;
    Value34 = -1;
    Value38 = -1;
    Value3C = -1;
    Value40 = 0;
    Value50 = 0;
    return this;
}

} /* namespace mapgenerator */
} /* namespace engine */

engine::mapgenerator::MapGenScanState *CC_THISCALL MapGenHook_MapGenScanState_Construct(engine::mapgenerator::MapGenScanState *self, int32_t side)
{
    return self->Construct(side);
}
