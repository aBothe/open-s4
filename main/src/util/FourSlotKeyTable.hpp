/* util/FourSlotKeyTable.hpp - a key lookup in a table of 4-slot buckets at 0x9F90B4 (a free helper: no class owns it; the owner is not
   identified). The bucket index is taken from the key's bits 4..11 and bits 20.. (signed); each bucket is four dwords, scanned in order
   until a slot equals the key or is 0. */
#ifndef S4R_UTIL_FOURSLOTKEYTABLE_HPP
#define S4R_UTIL_FOURSLOTKEYTABLE_HPP

#include "msvc6.h"

namespace util {

struct FourSlotKeyTable {
    /* 0x9F90B4: the first bucket of the table (16 bytes per bucket). */
    static inline const uintptr_t kTableAddress = EXE_ADDRESS(0x009F90B4);

    /* 0x5266D0 (cdecl, one argument: the key; plain ret; returns al). Bucket = ((key >> 4) & 0xFFF) + ((key >> 20) << 6), signed shifts. */
    static bool Contains(int32_t key);
};

} /* namespace util */

/* the hook entry (cdecl, plain ret; the result is in al) */
bool CC_CDECL S4R_FourSlotKeyTable_Contains_5266D0(int32_t key); /* 0x5266D0 (cdecl, plain ret) */

#endif
