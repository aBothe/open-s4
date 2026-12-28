/* game/names/NameValueMapHolder.hpp - the function-local static of 0x48FE80 at 0x779878: a pair {bool owns; CNameValueMap *map},
   the layout of a std::auto_ptr<CNameValueMap>. Instance() makes the name table once (the guard byte 0x779870, bit 0), keeps the
   result of its Build (0x48FF30) and registers Destroy with atexit. The name is a guess: the holder of the name table that the
   game's name lookups use (12 callers of 0x48FE80). Namespace game::names. */
#ifndef S4R_NAMEVALUEMAPHOLDER_HPP
#define S4R_NAMEVALUEMAPHOLDER_HPP

#include "msvc6.h"
#include "game/names/CNameValueMap.hpp"

namespace game::names {

struct NameValueMapHolder {
    uint8_t          owns;     /* +0x00: nonzero when map is the table made by Instance (the original stores Build's result != 0) */
    uint8_t          pad01[3]; /* +0x01 */
    CNameValueMap   *map;      /* +0x04: the table; freed by Destroy at exit */

    /* 0x48FE80 (cdecl, no arguments; ret 0; returns the holder at 0x779878): makes the table on the first call (the guard byte
       0x779870 bit 0, set before the allocation like the original), Build on a 0x10-byte block, then the atexit registration of
       Destroy. If Build throws, the block is freed (the original's unwind action). */
    static NameValueMapHolder *Instance();

    /* 0x48FF00 (cdecl, atexit; no arguments): destroys the table when the holder owns it, then frees its block */
    static void Destroy();

    /* 0x4963D0 (cdecl, no arguments; ret 0): clears the owns flag, then destroys and frees the table, owned or not. The name is a
       guess: the callers are not known; the same steps as Destroy, without its owns check. The map pointer is kept as it was. */
    static void ReleaseTable();
};

static_assert(offsetof(NameValueMapHolder, owns) == 0x00, "NameValueMapHolder::owns");
static_assert(offsetof(NameValueMapHolder, map) == 0x04, "NameValueMapHolder::map");
static_assert(sizeof(NameValueMapHolder) == 8, "NameValueMapHolder is a pair of a flag and a pointer");

} /* namespace game::names */

/* hook entry: 0x48FE80 (cdecl, no arguments; ret 0; returns the holder) */
game::names::NameValueMapHolder *CC_CDECL S4R_NameValueMapHolder_Instance();

/* hook entry: 0x48FF00 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_NameValueMapHolder_Destroy();

/* hook entry: 0x4963D0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_NameValueMapHolder_ReleaseTable();

#endif
