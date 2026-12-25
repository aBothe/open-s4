/*
 * KindEntryUpdate.cpp - the update of a kind entry of 0x4A5590. The object's class is not named: its fields are read by offset.
 * The callees are the rebuilt CMapObjectMgr::ReleaseId (0x455550) and CSettlers::AddSettler (0x4551D0); the call of 0x4546F0 is
 * left out because that address is a bare `ret 4` (no code runs, no register changes).
 */
#include "msvc6.h"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/KindEntryUpdate.hpp"

namespace game::simulation {

/* the globals and the tables of the original (dword pointers unless noted) */
#define KIND_OBJECT_TABLE_ADDR 0x00738A4Cu   /* the object of a kind: a dword per kind (index = the word at +2 of the object) */
#define MAP_WIDTH_ADDR         0x006829A8u   /* the map width (dword) */
#define ICON_TABLE_PTR_ADDR    0x00681E08u   /* the pointer to the icon table: a word per cell */
#define OWNER_GRID_PTR_ADDR    0x00681DFCu   /* the pointer to the object grid: a word per cell */
#define OWNER_RECORD_BASE      0x009040F8u   /* 20-byte records; the low nibble of the first dword is the owner */
#define OWNER_RECORD_SIZE      20u

static uint32_t ReadU32(uintptr_t addr)
{
    return *reinterpret_cast<const uint32_t *>(addr);
}

static uint16_t ReadU16(uintptr_t addr)
{
    return *reinterpret_cast<const uint16_t *>(addr);
}

static uint8_t ReadU8(uintptr_t addr)
{
    return *reinterpret_cast<const uint8_t *>(addr);
}

static void WriteU32(uintptr_t addr, uint32_t value)
{
    *reinterpret_cast<uint32_t *>(addr) = value;
}

/* the kind's object when it is set and of type 1 (its byte +0xA is 1), else 0 */
static uintptr_t TypeOneObjectOfKind(uint32_t kind)
{
    const uintptr_t obj = ReadU32(static_cast<uintptr_t>(KIND_OBJECT_TABLE_ADDR) + 4u * kind);
    if (obj == 0 || ReadU8(obj + 0x0A) != 1)
        return 0;
    return obj;
}

}

/* 0x4A5590 (thiscall, ret 0). The original order: the kind is the word at +2 of the object and the eax it leaves is the saved dword
   at +0xC until the flag word is read (then the flag word itself, and the settler's id once AddSettler runs). The map cell is
   y * width + x from the position dword at +0x18 (x low word, y high word, signed). */
uint32_t CC_THISCALL S4R_KindEntryUpdate_4A5590(void *selfPtr)
{
    using namespace game::simulation;
    const uintptr_t self = reinterpret_cast<uintptr_t>(selfPtr);
    const uint32_t saved = ReadU32(self + 0x0Cu);
    const uint32_t kind = ReadU16(self + 0x02u);

    const uintptr_t obj = TypeOneObjectOfKind(kind);
    if (obj == 0)
        return saved;

    const uint32_t position = ReadU32(obj + 0x18u);
    const uint32_t x = position & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(position) >> 16;

    /* eax holds the flag word from here to the first exits below */
    const uint32_t flags = ReadU32(obj + 0x14u);
    if ((flags & 0x8100u) != 0x100u)
        return flags;

    const uint32_t width = ReadU32(static_cast<uintptr_t>(MAP_WIDTH_ADDR));
    const uintptr_t iconTable = ReadU32(static_cast<uintptr_t>(ICON_TABLE_PTR_ADDR));
    const uint32_t cell = static_cast<uint32_t>(y) * width + x;
    if (ReadU16(iconTable + 2u * cell) != kind)
        return flags;

    WriteU32(obj + 0x14u, flags & ~0x100u);
    CMapObjectMgr::ReleaseId(static_cast<int>(kind));

    /* AddSettler(x, y, player = the saved dword, kind 1, count 0); the callee returns the settler's id, or 0 */
    const uint32_t settlerId = CSettlers::Instance().AddSettler(x, static_cast<unsigned>(y), saved, 1u, 0);
    if (static_cast<int32_t>(settlerId) <= 0)
        return settlerId;

    const uintptr_t ownerGrid = ReadU32(static_cast<uintptr_t>(OWNER_GRID_PTR_ADDR));
    const uint32_t cellAgain = static_cast<uint32_t>(y) * ReadU32(static_cast<uintptr_t>(MAP_WIDTH_ADDR)) + x;
    const uint32_t objectIndex = ReadU16(ownerGrid + 2u * cellAgain);
    const uint32_t owner = ReadU32(static_cast<uintptr_t>(OWNER_RECORD_BASE) + OWNER_RECORD_SIZE * objectIndex) & 0xFu;
    if (owner == saved)
        return settlerId;

    /* the object of the settler's id (type 1, else 0) is the argument of 0x4546F0, a bare `ret 4`: nothing else runs */
    return static_cast<uint32_t>(TypeOneObjectOfKind(settlerId));
}
