/*
 * KindEntryUpdate.cpp - the update of a kind entry of 0x4A5590. The object's class is not named: its fields are read by offset.
 * The callees are the rebuilt CMapObjectMgr::ReleaseId (0x455550) and CSettlers::AddSettler (0x4551D0); the call of 0x4546F0 is
 * left out because that address is a bare `ret 4` (no code runs, no register changes).
 */
#include "game/objects/ObjectBase.hpp"
#include "CFutureEvents.hpp"
#include "msvc6.h"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/KindEntryUpdate.hpp"

namespace game::simulation {

/* the kind's object when it is set and of type 1 (its byte +0xA is 1), else 0 */
static ObjectBase *TypeOneObjectOfKind(uint32_t kind)
{
    ObjectBase *const obj = game::simulation::CObjectList::Instance()[kind];
    if (obj == nullptr || static_cast<uint8_t>(obj->kind) != 1)
        return nullptr;
    return obj;
}

}

/* 0x4A5590 (thiscall, ret 0). The original order: the kind is the word at +2 of the object and the eax it leaves is the saved dword
   at +0xC until the flag word is read (then the flag word itself, and the settler's id once AddSettler runs). The map cell is
   y * width + x from the position dword at +0x18 (x low word, y high word, signed). */
uint32_t CC_THISCALL S4R_KindEntryUpdate_4A5590(void *selfPtr)
{
    using namespace game::simulation;
    /* the self is a record of the future events: the object's id, and the fourth value of Schedule (the player) */
    const CFutureEvents::Record *const self = static_cast<const CFutureEvents::Record *>(selfPtr);
    const uint32_t saved = self->arg4;
    const uint32_t kind = self->objectId;

    ObjectBase *const obj = TypeOneObjectOfKind(kind);
    if (obj == nullptr)
        return saved;

    const uint32_t position = static_cast<uint32_t>(static_cast<int>(obj->pos));
    const uint32_t x = position & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(position) >> 16;

    /* eax holds the flag word from here to the first exits below */
    const uint32_t flags = static_cast<uint32_t>(obj->flags);
    if ((flags & 0x8100u) != 0x100u)
        return flags;

    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint16_t *const iconTable = game::map::Landscape::Get().CellWords();
    const uint32_t cell = static_cast<uint32_t>(y) * width + x;
    if (iconTable[cell] != kind)
        return flags;

    obj->flags = static_cast<ObjectFlags>(flags & ~0x100u);
    CMapObjectMgr::ReleaseId(static_cast<int>(kind));

    /* AddSettler(x, y, player = the saved dword, kind 1, count 0); the callee returns the settler's id, or 0 */
    const uint32_t settlerId = CSettlers::Instance().AddSettler(x, static_cast<unsigned>(y), saved, 1u, 0);
    if (static_cast<int32_t>(settlerId) <= 0)
        return settlerId;

    const uint16_t *const tileIds = game::map::Landscape::Get().TileIds();
    const uint32_t cellAgain = static_cast<uint32_t>(y) * static_cast<uint32_t>(game::map::Landscape::Get().Size()) + x;
    const uint32_t tileIndex = tileIds[cellAgain];
    const uint32_t owner = game::map::TileRecord::At(tileIndex).OwningPlayer();
    if (owner == saved)
        return settlerId;

    /* the object of the settler's id (type 1, else 0) is the argument of 0x4546F0, a bare `ret 4`: nothing else runs */
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(TypeOneObjectOfKind(settlerId)));
}
