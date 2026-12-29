/**
 * @file CVehicleInfoMgr.cpp
 * @brief CVehicleInfoMgr (namespace game::info; vtable 0x005CB158, slot 0 is the init 0x0046C790)
 * @details
 *   `src/game/info/CVehicleInfoMgr.cpp` (with `CVehicleInfoMgr.hpp`)
 *   the init 0x0046C790 (`Init`, hooked); the XML loader it calls (0x0046C810, `LoadXml`) is in CVehicleInfoMgr_LoadXml.cpp.
 */

/* game/info/CVehicleInfoMgr.cpp - the init of the vehicle info manager. Rebuilt from 0x0046C790:
   1. If force is zero and the done flag at 0x00732B98 is set, return.
   2. Set the flag, clear the 0x2B2-dword record table at 0x007320C8.
   3. For each node of the list at 0x005CB058 (12 bytes: d, c, p; the list ends at a null p), copy the 23 dwords at p to the record
      at index d + 6*c, and set the byte at that record's +0x58 to 1.
   4. Unless loadFile is nonzero, call the XML loader (0x0046C810, LoadXml) on this. */
#include <string.h>

#include "game/objects/VehicleTypeData.hpp"
#include "game/info/CVehicleInfoMgr.hpp"

namespace game::info {

namespace {

/* the DLL variable of the global object (the exe's old place 0x732B94 is a moved global): zero-filled, so no constructor runs at
   start-up; SetVtableOnly constructs it */
alignas(4) uint8_t kVehicleInfoMgrStorage[sizeof(CVehicleInfoMgr)] = {};

/* One 12-byte node of the list at 0x005CB058: the record index parts d and c, and the pointer p to the 23 record dwords. */
struct InfoNode {
    uint32_t d;
    uint32_t c;
    const uint32_t *p;
};

static_assert(sizeof(InfoNode) == 12, "CVehicleInfoMgr: a list node is 12 bytes");

} /* namespace */

/* the global object: the DLL variable above (not a function-local static) */
CVehicleInfoMgr &CVehicleInfoMgr::Instance()
{
    return *reinterpret_cast<CVehicleInfoMgr *>(kVehicleInfoMgrStorage);
}

/* 0x0046CDF0 (cdecl, no arguments; ret 0): constructs the global object; the compiler stores its vtable pointer and nothing else */
void CVehicleInfoMgr::SetVtableOnly()
{
    new (&Instance()) CVehicleInfoMgr();
}

/* 0x0046C790 (thiscall, two byte arguments; ret 8): see the header. */
void CVehicleInfoMgr::Init(uint8_t force, uint8_t loadFile) {
    auto *flag = &Flag();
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
        LoadXml();
    }
}

} /* namespace game::info */

/* 0x0046CDF0: hook thunk of CVehicleInfoMgr::SetVtableOnly (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_CVehicleInfoMgr_SetVtableOnly()
{
    game::info::CVehicleInfoMgr::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* Hook entry point: the init 0x0046C790. The thunk passes the two byte arguments through and returns as the original (ret 8). */
void CC_THISCALL S4R_CVehicleInfoMgr_Init(game::info::CVehicleInfoMgr *self, uint8_t force, uint8_t loadFile) {
    self->CVehicleInfoMgr::Init(force, loadFile);
    S4R_NO_TAIL_JUMP();
}
