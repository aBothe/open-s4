/**
 * @file CVehicleInfoMgr.cpp
 * @brief CVehicleInfoMgr (namespace game::info; vtable 0x005CB158, slot 0 is the init 0x0046C790)
 * @details
 *   `src/game/info/CVehicleInfoMgr.cpp` (with `CVehicleInfoMgr.hpp`)
 *   the init 0x0046C790 (`Init`, hooked); the XML loader it calls (0x0046C810) stays original.
 */

/* game/info/CVehicleInfoMgr.cpp - the init of the vehicle info manager. Rebuilt from 0x0046C790:
   1. If force is zero and the done flag at 0x00732B98 is set, return.
   2. Set the flag, clear the 0x2B2-dword record table at 0x007320C8.
   3. For each node of the list at 0x005CB058 (12 bytes: d, c, p; the list ends at a null p), copy the 23 dwords at p to the record
      at index d + 6*c, and set the byte at that record's +0x58 to 1.
   4. Unless loadFile is nonzero, call the XML loader 0x0046C810 on this. */
#include <string.h>

#include "StoreVtable.hpp"
#include "game/objects/VehicleTypeData.hpp"
#include "game/info/CVehicleInfoMgr.hpp"

/* 0x0046CDF0 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void game::info::CVehicleInfoMgr::SetVtableOnly()
{
    StoreVtable<game::info::CVehicleInfoMgr::kVtable>(reinterpret_cast<void *>(game::info::CVehicleInfoMgr::kInstance));
}

void CC_CDECL S4R_CVehicleInfoMgr_SetVtableOnly()
{
    game::info::CVehicleInfoMgr::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

namespace game::info {

namespace {

/* One 12-byte node of the list at 0x005CB058: the record index parts d and c, and the pointer p to the 23 record dwords. */
struct InfoNode {
    uint32_t d;
    uint32_t c;
    const uint32_t *p;
};

static_assert(sizeof(InfoNode) == 12, "CVehicleInfoMgr: a list node is 12 bytes");

} /* namespace */

/* 0x0046C790 (thiscall, two byte arguments; ret 8): see the header. */
void CVehicleInfoMgr::Init(uint8_t force, uint8_t loadFile) {
    auto *flag = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(kFlagAddr));
    if (force == 0 && *flag != 0) {
        return;
    }
    *flag = 1;

    auto *table = reinterpret_cast<uint32_t *>(&game::simulation::VehicleTypeData::At(0));
    memset(table, 0, kTableDwords * sizeof(uint32_t));

    for (const auto *node = reinterpret_cast<const InfoNode *>(static_cast<uintptr_t>(kListAddr)); node->p != nullptr; ++node) {
        uint32_t index = node->d + 6u * node->c;
        uint32_t *record = table + kRecordDwords * index;
        memcpy(record, node->p, kRecordDwords * sizeof(uint32_t));
        reinterpret_cast<uint8_t *>(record)[0x58] = 1;
    }

    if (loadFile == 0) {
        using LoadXmlFn = void(CC_THISCALL *)(void *);
        reinterpret_cast<LoadXmlFn>(static_cast<uintptr_t>(kLoadXmlAddr))(this);
    }
}

} /* namespace game::info */

/* Hook entry point: the init 0x0046C790. The thunk passes the two byte arguments through and returns as the original (ret 8). */
void CC_THISCALL S4R_CVehicleInfoMgr_Init(game::info::CVehicleInfoMgr *self, uint8_t force, uint8_t loadFile) {
    self->Init(force, loadFile);
    S4R_NO_TAIL_JUMP();
}
