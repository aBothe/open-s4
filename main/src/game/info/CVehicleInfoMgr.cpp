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
   3. For each node of the list kNodes (d, c, p), copy the 23 dwords at p to the record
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

/* the records of the list (0x5CAC38 of the original, 23 dwords each) */
static_assert(sizeof(game::simulation::VehicleTypeData) == CVehicleInfoMgr::kRecordDwords * sizeof(uint32_t), "a record");

constexpr uint32_t kRecords[11][CVehicleInfoMgr::kRecordDwords] = {
    {5, 1, 2, 1, 10, 4, 8, 1, 2, 6, 8192, 6, 250, 2, 50, 2, 85, 0, 2, 10, 2, 40, 0},
    {5, 1, 2, 1, 10, 4, 8, 1, 2, 6, 8192, 6, 250, 2, 50, 3, 85, 0, 2, 10, 0, 0, 0},
    {5, 1, 2, 1, 10, 4, 8, 1, 2, 6, 8192, 6, 250, 2, 50, 4, 85, 0, 2, 10, 17, 40, 0},
    {5, 1, 2, 1, 10, 4, 8, 1, 2, 6, 8192, 6, 250, 2, 50, 10, 85, 0, 2, 10, 40, 40, 0},
    {5, 1, 2, 2, 11, 4, 17, 10, 11, 6, 8192, 6, 75, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {5, 1, 2, 3, 11, 4, 26, 19, 20, 6, 16384, 8, 75, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {5, 1, 4, 4, 8, 3, 28, 28, 29, 0, 270336, 8, 125, 2, 50, 2, 85, 92, 5, 28, 2, 40, 0},
    {5, 1, 4, 4, 8, 3, 28, 28, 29, 0, 270336, 8, 125, 2, 50, 6, 0, 0, 9, 28, 0, 0, 0},
    {5, 1, 4, 4, 8, 3, 28, 28, 29, 0, 270336, 8, 125, 2, 50, 4, 85, 92, 13, 28, 17, 40, 0},
    {5, 1, 4, 4, 8, 3, 28, 28, 29, 0, 270336, 8, 125, 2, 50, 10, 85, 92, 13, 28, 40, 40, 0},
    {5, 1, 4, 5, 9, 3, 37, 37, 39, 6, 16384, 8, 75, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

/* One node of the list (0x5CB058 of the original): the record index parts d and c, and the 23 record dwords. */
struct InfoNode {
    uint32_t d;
    uint32_t c;
    const uint32_t *p;
};

constexpr InfoNode kNodes[20] = {
    {1, 0, kRecords[0]},
    {1, 1, kRecords[1]},
    {1, 2, kRecords[2]},
    {1, 4, kRecords[3]},
    {2, 0, kRecords[4]},
    {2, 1, kRecords[4]},
    {2, 2, kRecords[4]},
    {2, 4, kRecords[4]},
    {3, 0, kRecords[5]},
    {3, 1, kRecords[5]},
    {3, 2, kRecords[5]},
    {3, 4, kRecords[5]},
    {4, 0, kRecords[6]},
    {4, 1, kRecords[7]},
    {4, 2, kRecords[8]},
    {4, 4, kRecords[9]},
    {5, 0, kRecords[10]},
    {5, 1, kRecords[10]},
    {5, 2, kRecords[10]},
    {5, 4, kRecords[10]},
};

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

    game::simulation::VehicleTypeData *const table = &game::simulation::VehicleTypeData::At(0);
    memset(table, 0, kTableDwords * sizeof(uint32_t));

    for (const InfoNode &entry : kNodes) {
        const InfoNode *const node = &entry;
        uint32_t index = node->d + 6u * node->c;
        game::simulation::VehicleTypeData *const record = table + index;
        memcpy(record, node->p, kRecordDwords * sizeof(uint32_t));
        record->present58 = 1;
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
