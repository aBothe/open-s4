/* game/CellRecordMap.cpp - see CellRecordMap.hpp */
#include "game/CellRecordMap.hpp"
#include "game/CellRecordPair.hpp"

namespace game::simulation {

/* 0x41B9D0: the record of `index` starts at 0x627770 + index * 120 (fifteen pairs) */
uint32_t CellRecordMap::Find(uint32_t key, uint32_t index)
{
    const CellRecordPair *p = reinterpret_cast<const CellRecordPair *>(static_cast<uintptr_t>(0x00627770u + index * 120u));
    if (p->key == 0)
        return key;
    do {
        if (p->key == key)
            return p->value;
        p++;
    } while (p->key != 0);
    return key;
}

}

/* the hook entry */
uint32_t CC_STDCALL S4R_CellRecordMap_Find(uint32_t key, uint32_t index) { return game::simulation::CellRecordMap::Find(key, index); }
