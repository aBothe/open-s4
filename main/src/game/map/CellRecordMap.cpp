/* game/CellRecordMap.cpp - see CellRecordMap.hpp */
#include "game/map/CellRecordMap.hpp"
#include "game/map/CellRecordPair.hpp"

namespace game::map {

namespace {

/* the records, fifteen pairs each (0x627770 of the original) */
constexpr CellRecordPair kRecords[75] = {
    {1, 16}, {5, 34}, {6, 8}, {13, 30}, {19, 16},
    {23, 37}, {35, 37}, {26, 30}, {39, 30}, {42, 16},
    {41, 37}, {38, 34}, {0, 0}, {0, 0}, {0, 0},
    {1, 19}, {6, 5}, {13, 26}, {30, 26}, {35, 23},
    {37, 23}, {39, 26}, {42, 19}, {41, 23}, {38, 5},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {5, 6}, {19, 1}, {23, 35}, {30, 13}, {26, 13},
    {37, 35}, {39, 13}, {42, 1}, {41, 35}, {38, 6},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {30, 39}, {26, 39}, {13, 39}, {5, 38}, {6, 38},
    {37, 41}, {23, 41}, {35, 41}, {19, 42}, {1, 42},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
};

} /* namespace */

/* 0x41B9D0: the record of `index` starts at kRecords[index * 15] */
uint32_t CellRecordMap::Find(uint32_t key, uint32_t index)
{
    const CellRecordPair *p = kRecords + index * 15u;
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
uint32_t CC_STDCALL S4R_CellRecordMap_Find(uint32_t key, uint32_t index) { return game::map::CellRecordMap::Find(key, index); }
