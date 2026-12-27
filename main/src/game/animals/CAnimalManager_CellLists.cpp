/* CAnimalManager_CellLists.cpp - CAnimalManager (CAnimalManager.hpp): 0x416050 (IsInCells134) and 0x416140 (IsInCells144), the two
   scans of the packed-cell lists, the same code as IsInCells154 (CAnimalManager.cpp, 0x416230) over the other lists. */
#include "game/animals/CAnimalManager.hpp"

namespace game {
namespace animals {

/* 0x416050 (thiscall, two arguments: x, y; ret 8; returns al): the key is (y << 16) + x, compared dword by dword with cells134
   (first at +0x138, last at +0x13C); the count is the byte span divided by four, as the original's sar 2 */
bool CAnimalManager::IsInCells134(int x, int y)
{
    uint32_t key = ((uint32_t)y << 16) + (uint32_t)x;
    if (cells134.first == 0)
        return false;
    uint32_t count = (uint32_t)(cells134.last - cells134.first);
    for (uint32_t i = 0; i < count; ++i) {
        if (cells134.first[i] == key)
            return true;
    }
    return false;
}

/* 0x416140 (thiscall, two arguments: x, y; ret 8; returns al): the same scan over cells144 (first at +0x148, last at +0x14C) */
bool CAnimalManager::IsInCells144(int x, int y)
{
    uint32_t key = ((uint32_t)y << 16) + (uint32_t)x;
    if (cells144.first == 0)
        return false;
    uint32_t count = (uint32_t)(cells144.last - cells144.first);
    for (uint32_t i = 0; i < count; ++i) {
        if (cells144.first[i] == key)
            return true;
    }
    return false;
}

}
}

/* the hook thunks are in the global namespace (declared in CAnimalManager.hpp) */
bool CC_THISCALL S4R_CAnimalManager_IsInCells134(game::animals::CAnimalManager *self, int x, int y)
{
    const bool result = self->IsInCells134(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CAnimalManager_IsInCells144(game::animals::CAnimalManager *self, int x, int y)
{
    const bool result = self->IsInCells144(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
