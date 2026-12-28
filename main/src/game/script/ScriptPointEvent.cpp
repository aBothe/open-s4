/* game/script/ScriptPointEvent.cpp - 0x481BE0 (cdecl, no arguments; ret 0), a Lua command. Listing order:
 *   - the holder is [0x7792A0]+0x0C (CGameScriptManager::OfGameRun()->lua); arguments 1 and 2 are read as _ftol(lua_tonumber(...))
 *     (ReadIntArgument: select, LuaCheckArg, then the number). x and y are the two values.
 *   - the base point: X0 = x, but 100 when x < 16 (signed); Y0 = y, but 100 when y < 16 (signed).
 *   - count = the word at 0x66E5D2. Entries 0..count (inclusive) of the offset table at 0x66E6ED (4-byte stride, dx at -1,
 *     dy at 0, signed bytes) are used: the cell (X0 + dx, Y0 + dy) is inside the map when both coordinates are below the
 *     width (unsigned compare, width at 0x6829A8; the cell index is y * width + x, the cell words at 0x681E08).
 *   - a cell word above 0 gives the object id; CObjectList::KindOneIdOrZero (0x402D70, rebuilt) gives the index (0 = none), and the
 *     object of that index whose flag byte at +0x14 has a bit of 0x0F gets vtable slot 8 (+0x20) with the argument 0xFA. */
#include "msvc6.h"
#include "game/script/ScriptPointEvent.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/Landscape.hpp"
#include "game/CellOffsetTable.hpp"

namespace game::script {

void CC_CDECL ScriptPointEvent_481BE0()
{
    SLuaHolder *holder = CGameScriptManager::OfGameRun()->lua;
    const int32_t x = ReadIntArgument(holder, 1);
    const int32_t y = ReadIntArgument(holder, 2);

    const int32_t baseX = (x < 16) ? 100 : x;
    const int32_t baseY = (y < 16) ? 100 : y;
    const uint32_t count = game::CellOffsetTable::LastStepOfRing(5);
    const int32_t width = game::map::Landscape::Get().Size();

    uint32_t i = 0;
    while (i <= count) {
        /* the offset pair i: dx at the byte -1 of the 4-byte entry, dy at its byte 0 (both signed) */
        const int32_t dx = *reinterpret_cast<const int8_t *>(uintptr_t(EXE_ADDRESS(0x0066E6EDu) + 4u * i - 1u));
        const int32_t dy = *reinterpret_cast<const int8_t *>(uintptr_t(EXE_ADDRESS(0x0066E6EDu) + 4u * i));
        i++;

        const int32_t cx = baseX + dx;
        const int32_t cy = baseY + dy;
        if (static_cast<uint32_t>(cx) >= static_cast<uint32_t>(width) || static_cast<uint32_t>(cy) >= static_cast<uint32_t>(width)) {
            continue;
        }
        const uint32_t cell = static_cast<uint32_t>(cy) * static_cast<uint32_t>(width) + static_cast<uint32_t>(cx);
        const uint32_t id = game::map::Landscape::Get().CellWords()[cell];
        if (id == 0) {
            continue;
        }
        const uint32_t index = simulation::CObjectList::KindOneIdOrZero(id);
        if (index == 0) {
            continue;
        }
        simulation::ObjectBase *obj = simulation::CObjectList::Instance()[index];
        if ((reinterpret_cast<const uint8_t *>(obj)[0x14] & 0x0F) == 0) {
            continue;
        }
        /* vtable slot 8 (byte offset 0x20), thiscall with the argument 0xFA */
        void **vtbl = *reinterpret_cast<void ***>(obj);
        ((void(CC_THISCALL *)(void *, int32_t))vtbl[8])(obj, 0xFA);
    }
}

}
