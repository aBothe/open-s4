/* io/xml/PredefinedEntityTable.cpp - see PredefinedEntityTable.hpp.
 *
 * 0x591110 (original, the part that matters; the temporaries' state writes are left out) - one entity:
 *   key   = std::string(name)                         (assign of the literal)
 *   copy  = std::string(key)                          (0x5944E0, the copy constructor)
 *   insert(&result, copy)                             (0x594690 for lt, gt, amp; 0x5943D0 for apos, quot)
 *   result.node->character = character                (mov byte [node + 0x1C], value)
 *   free copy, free key
 * The original copies the pair<iterator, bool> of lt, gt and amp once more (0x594D60) before the store; that copy has no effect and
 * is not repeated. The map's insert helpers are called by their addresses; their signatures are read from their listings.
 */
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "io/xml/PredefinedEntityTable.hpp"

namespace io {
namespace xml {

namespace {

/* 0x594690 (thiscall: the map in ecx; stack: the result pair, then the key (const std::string &); ret 8) */
using MapInsertLowerBoundFn = void(CC_THISCALL *)(void *map, PredefinedEntityTable::InsertResult *result,
                                                 const msvc6::MsvcString *key);
/* 0x5943D0 (thiscall: the map in ecx; stack: the result pair, then the key (const std::string &); ret 8; eax is the result) */
using MapInsertIndexFn = void(CC_THISCALL *)(void *map, PredefinedEntityTable::InsertResult *result,
                                            const msvc6::MsvcString *key);

constexpr uintptr_t kMapInsertLowerBoundAddress = 0x00594690;
constexpr uintptr_t kMapInsertIndexAddress = 0x005943D0;

/* one entity of the table: the key is the name, the value the character stored in the node the insert returns */
void StoreEntity(const char *name, uint8_t character, bool insertByIndexHelper)
{
    msvc6::MsvcString key;
    key.Init(name);
    msvc6::UnwindGuard releaseKey([&key] { key.Free(); });

    msvc6::MsvcString copy;
    copy.InitEmpty();
    msvc6::UnwindGuard releaseCopy([&copy] { copy.Free(); });
    copy.Assign(key);

    PredefinedEntityTable::InsertResult result{};
    void *map = &PredefinedEntityTable::Map();
    if (insertByIndexHelper)
        ((MapInsertIndexFn)kMapInsertIndexAddress)(map, &result, &copy);
    else
        ((MapInsertLowerBoundFn)kMapInsertLowerBoundAddress)(map, &result, &copy);

    result.node->character = character;

    releaseCopy.Dismiss();
    copy.Free();
    releaseKey.Dismiss();
    key.Free();
}

} /* namespace */

/* 0x591110 (no this, no arguments; ret 0) */
void PredefinedEntityTable::Initialize()
{
    StoreEntity("lt", '<', false);
    StoreEntity("gt", '>', false);
    StoreEntity("amp", '&', false);
    StoreEntity("apos", '\'', true);
    StoreEntity("quot", '"', true);
}

} /* namespace xml */
} /* namespace io */

/* hook thunk of 0x591110 */
void CC_CDECL S4R_PredefinedEntityTable_Initialize(void)
{
    io::xml::PredefinedEntityTable::Initialize();
    S4R_NO_TAIL_JUMP();
}
