/* game/ai/sectors/CAIKeyedRecordList.hpp - CAIKeyedRecordList: a short list kept inside an object, with a count dword at +4 and
   12-byte records (the key dword first). Record k (1-based, up to the count) starts at +0x8 + 12 * k. The lists of
   CAINormalSectorAI at +0x420, +0x5AC and +0x738 have this layout (their insert, 0x50B5D0, is not rebuilt yet). Namespace
   game::ai::sectors. */
#ifndef S4R_CAIKEYEDRECORDLIST_HPP
#define S4R_CAIKEYEDRECORDLIST_HPP

#include "msvc6.h"

namespace game::ai::sectors {

class CAIKeyedRecordList {
public:
    /* the offset of the count dword and the stride of the records (12 bytes); record k starts at kRecordBase + kRecordStride * k */
    enum : uint32_t {
        kCount = 0x4,
        kRecordBase = 0x8,
        kRecordStride = 0xC
    };

    /* 0x50B530 (thiscall, one stack argument: the key, ret 4): the 1-based index of the first record whose key is the argument,
       searched from record 1 to the count; 0 when there is none (also when the count is below 1). */
    int32_t FindIndex(uint32_t key);
};

}

int32_t CC_THISCALL S4R_CAIKeyedRecordList_FindIndex(game::ai::sectors::CAIKeyedRecordList *self, uint32_t key); /* 0x50B530 (thiscall, ret 4) */

#endif
