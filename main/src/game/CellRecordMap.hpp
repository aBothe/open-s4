/* game/CellRecordMap.hpp - a table of small (key, value) maps at 0x627770 (a guess: the name says what the code does, not what the
   records mean). Each index has a record of fifteen pairs (120 bytes), the list ends at the first pair with key 0. The lookup
   is used by the cell code of the pile role (0x41B6F0) and by other cell functions of the original; their meaning is not known
   yet, so the name stays a description of the table. */
#ifndef S4R_CELLRECORDMAP_HPP
#define S4R_CELLRECORDMAP_HPP

#include "msvc6.h"

namespace game::simulation {

struct CellRecordPair {
    uint32_t key;    /* +0: the key; 0 ends the record */
    uint32_t value;  /* +4: the value that the key maps to */
};

class CellRecordMap {
public:
    /* 0x41B9D0 (stdcall, two arguments; ret 8): the value of the first pair of record `index` whose key is `key`, or `key`
       itself when the record has no such pair (and when the record is empty). The index is not range checked, as in the original. */
    static uint32_t Find(uint32_t key, uint32_t index);
};

}

/* the hook entry (stdcall, ret 8) */
uint32_t CC_STDCALL S4R_CellRecordMap_Find(uint32_t key, uint32_t index);

#endif
