/* ObjectStoreWordAtAnchor.cpp - a free function of game::objects (no owner class): 0x44B4D0 (stdcall, one argument; ret 4; returns ax).
   The thunk S4R_ObjectStoreWordAtAnchor is declared in game/objects/ObjectBase.hpp, which GameStart.cpp includes. */
#include "game/objects/ObjectBase.hpp"
#include "game/map/Landscape.hpp"
#include "game/roles/SettlerTables.hpp"

namespace game {
namespace objects {

/* 0x44B4D0 (stdcall, one stack argument: the object; ret 4; returns ax). The name is a guess: the word of the object store at the
   cell of the object's position moved back by the record offset of its type. The record index is 11 * (type + 70 * race), where
   the race is the low nibble of the byte at +0x20 (Race()). The record is the dword at 0x72E154 + 4 * index, and its signed byte
   at +0xD is the offset d. The cell is (y - d) * Size() + (x - d), with x the low word of the position and y its signed high word.
   There is no bounds check, as in the original. */
uint16_t ObjectStoreWordAtAnchor(game::simulation::ObjectBase *obj)
{
    const uint32_t race = static_cast<uint32_t>(obj->Race());
    const uint32_t recordIndex = 11u * (static_cast<uint32_t>(obj->type) + 70u * race);
    const uint32_t recordAddress = game::roles::SettlerTables::Instance().entries[recordIndex / 11u].recordAddress;
    const int32_t offset = static_cast<int8_t>(reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(recordAddress))[0x0D]);

    const int32_t x = obj->pos.X();
    const int32_t y = obj->pos.Y();
    const game::map::Landscape landscape = game::map::Landscape::Get();
    const int32_t cell = (y - offset) * landscape.Size() + (x - offset);
    return landscape.ObjectStore()[cell];
}

}
}

/* the hook thunk is in the global namespace, as the other thunks (declared in game/objects/ObjectBase.hpp) */
uint16_t CC_STDCALL S4R_ObjectStoreWordAtAnchor(game::simulation::ObjectBase *obj)
{
    const uint16_t result = game::objects::ObjectStoreWordAtAnchor(obj);
    S4R_NO_TAIL_JUMP();
    return result;
}
