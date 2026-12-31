/*
 * WordGrid.cpp - engine::mapgenerator::WordGrid. Memory comes from MSVCRT's operator new and free
 * (MapGenAllocator).
 */
#include "engine/mapgenerator/MapGenAllocator.hpp"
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
    Data   = static_cast<uint16_t *>(MapGenAllocator::Allocate(bytes));
    return this;
}

/* 0x1A801CC0: push [ecx]; call 0x1A807CE0 (free); pop ecx; ret */
void WordGrid::Free()
{
    MapGenAllocator::Free(Data);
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
