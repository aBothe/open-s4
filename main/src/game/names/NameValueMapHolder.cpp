/* game/names/NameValueMapHolder.cpp - NameValueMapHolder::Instance (0x48FE80) and its atexit destructor (0x48FF00, here the
   static Destroy: the registration of the original is replaced by this one). The table's destructor
   (0x48FBC0) is that of its map. */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "msvc6_crt.h"
#include "UnwindGuard.hpp"
#include "game/names/NameValueMapHolder.hpp"

namespace game::names {

namespace {

/* the holder is a global (0x779878 in the original); bit 0 of the guard byte means it is made */
alignas(4) uint8_t g_holder[sizeof(NameValueMapHolder)];
uint8_t g_guard;

} /* namespace */

/* 0x48FF00 (cdecl, atexit): when the holder owns a table, the table's destructor runs and the block is freed */
void NameValueMapHolder::Destroy()
{
    NameValueMapHolder *const holder = reinterpret_cast<NameValueMapHolder *>(g_holder);
    if (holder->owns == 0)
        return;
    CNameValueMap *const map = holder->map;
    if (map == nullptr)
        return;
    msvc6::NameMap::Destroy(map->map);
    msvc6::OperatorDelete(map);
}

/* 0x4963D0 (cdecl, no arguments; ret 0): the holder is made by Instance first (0x48FE80), then owns is cleared, the table is
   destroyed and freed; the map pointer stays in the holder, as the original leaves it. */
void NameValueMapHolder::ReleaseTable()
{
    NameValueMapHolder *const holder = Instance();
    CNameValueMap *const map = holder->map;
    holder->owns = 0;
    if (map == nullptr)
        return;
    msvc6::NameMap::Destroy(map->map);
    msvc6::OperatorDelete(map);
}

/* 0x48FE80 (cdecl, no arguments; ret 0; returns the holder): see the header. */
NameValueMapHolder *NameValueMapHolder::Instance()
{
    NameValueMapHolder *const holder = reinterpret_cast<NameValueMapHolder *>(g_holder);
    uint8_t *const guard = &g_guard;
    if ((*guard & 1u) == 0) {
        *guard |= 1u;
        CNameValueMap *map = nullptr;
        void *const block = msvc6::OperatorNew(0x10);
        if (block != nullptr) {
            msvc6::UnwindGuard freeBlock([block] { msvc6::OperatorDelete(block); });
            map = static_cast<CNameValueMap *>(block)->Build();
            freeBlock.Dismiss();
        }
        holder->owns = map != nullptr ? 1 : 0;
        holder->map = map;
        game_atexit(&NameValueMapHolder::Destroy);
    }
    return holder;
}

} /* namespace game::names */

/* 0x48FE80 (cdecl, no arguments; ret 0; returns the holder) */
game::names::NameValueMapHolder *CC_CDECL S4R_NameValueMapHolder_Instance()
{
    return game::names::NameValueMapHolder::Instance();
}

/* 0x4963D0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_NameValueMapHolder_ReleaseTable()
{
    game::names::NameValueMapHolder::ReleaseTable();
}

void CC_CDECL S4R_NameValueMapHolder_Destroy()
{
    game::names::NameValueMapHolder::Destroy();
}
