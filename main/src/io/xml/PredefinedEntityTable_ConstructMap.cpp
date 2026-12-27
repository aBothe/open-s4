/**
 * @file PredefinedEntityTable_ConstructMap.cpp
 * @brief PredefinedEntityTable::ConstructMap (0x590FD0; see PredefinedEntityTable.hpp)
 * @details
 *   Function 0x590FD0 of S4_Main.exe (no this, no arguments; ret 0). The original:
 *     push ecx                                   (a scratch dword, restored by the pop)
 *     eax = esp+2; ecx = esp+3                   (two byte slots: the allocator and the comparator of the map)
 *     push eax; push ecx
 *     ecx = 0xA32A50; call 0x5942D0              (the map's constructor, thiscall, two stack arguments; ret 8)
 *     pop ecx; ret
 *   The two bytes hold the empty allocator and comparator objects of the original; they carry no meaning and are passed as zeros.
 */

#include "io/xml/PredefinedEntityTable.hpp"

namespace io {
namespace xml {

namespace {
/* the map's constructor (thiscall: the map in ecx; two stack arguments: the allocator and the comparator, both pointers to bytes; ret 8) */
constexpr uintptr_t kMapConstructorAddress = 0x005942D0u;
using MapConstructorFn = void(CC_THISCALL *)(void *map, const uint8_t *allocatorByte, const uint8_t *comparatorByte);
} // namespace

/* 0x590FD0 (no this, no arguments; ret 0) */
void PredefinedEntityTable::ConstructMap()
{
    const uint8_t allocatorByte = 0;
    const uint8_t comparatorByte = 0;
    reinterpret_cast<MapConstructorFn>(kMapConstructorAddress)(&Map(), &allocatorByte, &comparatorByte);
}

} // namespace xml
} // namespace io

void CC_CDECL S4R_PredefinedEntityTable_ConstructMap(void)
{
    io::xml::PredefinedEntityTable::ConstructMap();
    S4R_NO_TAIL_JUMP();
}
