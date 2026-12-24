/*
 * WordGrid.cpp - engine::mapgenerator::WordGrid. Memory comes from the DLL's own IAT: operator new (slot 0x1A808018, the thunk
 * at 0x1A807CEC) and free (slot 0x1A808000, the thunk at 0x1A807CE0).
 */
#include "engine/mapgenerator/WordGrid.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A801C90: eax = size; ecx = size*size*2; mov [esi+4],eax; mov [esi+8],eax; push ecx; call 0x1A807CEC (??2); add esp,4;
 * mov [esi],eax; mov eax,esi; ret 4. No clearing. */
WordGrid *WordGrid::Construct(int size)
{
    unsigned bytes = static_cast<unsigned>(size * size) * 2u;
    Width  = size;
    Height = size;
    Data   = static_cast<uint16_t *>(((void *(CC_CDECL *)(unsigned))IAT_PTR(0x1A808018))(bytes));
    return this;
}

/* 0x1A801CC0: push [ecx]; call 0x1A807CE0 (free); pop ecx; ret */
void WordGrid::Free()
{
    ((void (CC_CDECL *)(void *))IAT_PTR(0x1A808000))(Data);
}

/* 0x1A801CD0: x = arg1 (esi), y = arg2 (edx); x >= Width, x < 0, y >= Height, y < 0 -> 0 (ax); else
 * Data[Width*y + x] (movzx by word index ecx+eax*2 in the listing) */
uint16_t WordGrid::Get(int x, int y) const
{
    if (x >= Width || x < 0 || y >= Height || y < 0)
        return 0;
    return Data[Width * y + x];
}

/* 0x1A801D10: same bounds as Get; the value is the low word of [esp+0x10] */
void WordGrid::Set(int x, int y, uint16_t v)
{
    if (x >= Width || x < 0 || y >= Height || y < 0)
        return;
    Data[Width * y + x] = v;
}

/* 0x1A801D50: edi = Data; ecx = Height*Width*2; rep stosd (ecx>>2) then rep stosb (ecx&3) with eax = 0 */
void WordGrid::Clear()
{
    __builtin_memset(Data, 0, static_cast<unsigned>(Height * Width) * 2u);
}

} // namespace mapgenerator
} // namespace engine

engine::mapgenerator::WordGrid *CC_THISCALL MapGenHook_WordGrid_Construct(engine::mapgenerator::WordGrid *self, int size) { return self->Construct(size); }
void CC_THISCALL MapGenHook_WordGrid_Free(engine::mapgenerator::WordGrid *self) { self->Free(); }
uint16_t CC_THISCALL MapGenHook_WordGrid_Get(engine::mapgenerator::WordGrid *self, int x, int y) { return self->Get(x, y); }
void CC_THISCALL MapGenHook_WordGrid_Set(engine::mapgenerator::WordGrid *self, int x, int y, uint16_t v) { self->Set(x, y, v); }
void CC_THISCALL MapGenHook_WordGrid_Clear(engine::mapgenerator::WordGrid *self) { self->Clear(); }
