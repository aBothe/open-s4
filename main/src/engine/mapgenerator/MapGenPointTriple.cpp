/*
 * MapGenPointTriple.cpp - the pair accessors of MapGenerator.dll (0x1A806A20 .. 0x1A806AB0). Each is 16 to 21 bytes.
 */
#include "engine/mapgenerator/MapGenPointTriple.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A806A20: mov eax,[esp+4]; mov edx,[esp+8]; mov [ecx],eax; mov [ecx+4],edx; ret 8 */
void MapGenPointTriple::SetFirst(int32_t x, int32_t y)
{
    FirstX = x;
    FirstY = y;
}

/* 0x1A806A30: mov edx,[esp+4]; mov eax,[ecx]; mov [edx],eax; mov eax,[ecx+4]; mov ecx,[esp+8]; mov [ecx],eax; ret 8 */
void MapGenPointTriple::GetFirst(int32_t *x, int32_t *y) const
{
    *x = FirstX;
    *y = FirstY;
}

/* 0x1A806A50: mov edx,[esp+4]; mov eax,[ecx+8]; mov [edx],eax; mov eax,[ecx+0xC]; mov ecx,[esp+8]; mov [ecx],eax; ret 8 */
void MapGenPointTriple::GetSecond(int32_t *x, int32_t *y) const
{
    *x = SecondX;
    *y = SecondY;
}

/* 0x1A806A70: mov eax,[esp+4]; mov edx,[esp+8]; mov [ecx+8],eax; mov [ecx+0xC],edx; ret 8 */
void MapGenPointTriple::SetSecond(int32_t x, int32_t y)
{
    SecondX = x;
    SecondY = y;
}

/* 0x1A806A90: mov eax,[esp+4]; mov edx,[esp+8]; mov [ecx+0x10],eax; mov [ecx+0x14],edx; ret 8 */
void MapGenPointTriple::SetThird(int32_t x, int32_t y)
{
    ThirdX = x;
    ThirdY = y;
}

/* 0x1A806AB0: mov edx,[esp+4]; mov eax,[ecx+0x10]; mov [edx],eax; mov eax,[ecx+0x14]; mov ecx,[esp+8]; mov [ecx],eax; ret 8 */
void MapGenPointTriple::GetThird(int32_t *x, int32_t *y) const
{
    *x = ThirdX;
    *y = ThirdY;
}

} /* namespace mapgenerator */
} /* namespace engine */

/* ---- thunks: original calling convention and ret N ---- */

void CC_THISCALL MapGenHook_MapGenPointTriple_SetFirst(engine::mapgenerator::MapGenPointTriple *self, int32_t x, int32_t y) { self->SetFirst(x, y); }
void CC_THISCALL MapGenHook_MapGenPointTriple_GetFirst(engine::mapgenerator::MapGenPointTriple *self, int32_t *x, int32_t *y) { self->GetFirst(x, y); }
void CC_THISCALL MapGenHook_MapGenPointTriple_GetSecond(engine::mapgenerator::MapGenPointTriple *self, int32_t *x, int32_t *y) { self->GetSecond(x, y); }
void CC_THISCALL MapGenHook_MapGenPointTriple_SetSecond(engine::mapgenerator::MapGenPointTriple *self, int32_t x, int32_t y) { self->SetSecond(x, y); }
void CC_THISCALL MapGenHook_MapGenPointTriple_SetThird(engine::mapgenerator::MapGenPointTriple *self, int32_t x, int32_t y) { self->SetThird(x, y); }
void CC_THISCALL MapGenHook_MapGenPointTriple_GetThird(engine::mapgenerator::MapGenPointTriple *self, int32_t *x, int32_t *y) { self->GetThird(x, y); }

