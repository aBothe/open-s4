/* game/info/CVehicleInfoMgr.hpp - the vehicle info manager CVehicleInfoMgr (RTTI vtable 0x005CB158; no object of its own is decoded).
   Its vtable slot 0 is the init 0x0046C790, rebuilt here as CVehicleInfoMgr::Init. Slots 1 to 8 of the vtable are constants (1, 1, 1, 8,
   16, 16, 16, 1), not code. The init fills the 92-byte record table at 0x007320C8 (30 records of 23 dwords, 0x2B2 dwords in all) from
   the list at 0x005CB058 (12-byte nodes: d at +0, c at +4, a record pointer p at +8, the list ends at a null p), and loads
   GameData\VehicleInfo.xml through LoadXml (0x0046C810, rebuilt in CVehicleInfoMgr_LoadXml.cpp). The init's done-flag is the byte at 0x00732B98. */
#ifndef S4R_CVEHICLEINFOMGR_HPP
#define S4R_CVEHICLEINFOMGR_HPP

#include "msvc6.h"

/* hook thunk of game::info::CVehicleInfoMgr::SetVtableOnly (0x0046CDF0) */
void CC_CDECL S4R_CVehicleInfoMgr_SetVtableOnly();

namespace game::info {

class CVehicleInfoMgr {
public:
    static inline const uint32_t kVtable = EXE_ADDRESS(0x005CB158); /* stored at +0x00 of the object */
    static inline const uint32_t kInstance = EXE_ADDRESS(0x00732B94); /* the global object (the store at 0x0046CDF0 writes its vptr) */

    /* 0x0046CDF0 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();
    /* The record table: 0x2B2 dwords at 0x007320C8. A record is 23 dwords (92 bytes) at index d + 6*c (the same index that
       CVehicle uses: word0C + 6 * static_cast<unsigned>(Race())). */
    static constexpr uint32_t kTableDwords = 0x2B2;
    /* The record size in dwords; the copied record also gets a byte 1 at its offset 0x58. */
    static constexpr uint32_t kRecordDwords = 0x17;
    /* The done flag of the init: 1 once the table has been filled. */
    static inline const uint32_t kFlagAddr = EXE_ADDRESS(0x00732B98);
    /* The list of record sources: 12-byte nodes starting at 0x005CB058. */
    static inline const uint32_t kListAddr = EXE_ADDRESS(0x005CB058);
    /* 0x0046C790 (thiscall, two byte arguments; ret 8): force (nonzero: refill even when the flag is set) and loadFile (nonzero: skip
       the XML load). With force zero and the flag set, it returns at once. Otherwise it sets the flag, clears the table, copies every
       list record into it, and, unless loadFile is nonzero, calls LoadXml on this. */
    void Init(uint8_t force, uint8_t loadFile);

    /* 0x0046C810 (thiscall, no arguments; ret 0): reads GameData\VehicleInfo.xml and fills the record table from its types and
       their children. See CVehicleInfoMgr_LoadXml.cpp for the steps and the catch of the parser's exception. */
    void LoadXml();
};

static_assert(CVehicleInfoMgr::kRecordDwords * 4 == 0x5C, "CVehicleInfoMgr: a record is 92 bytes");
static_assert(CVehicleInfoMgr::kTableDwords == 0x2B2, "CVehicleInfoMgr: the table is 0x2B2 dwords");

} /* namespace game::info */

/* Hook entry point: the init 0x0046C790 (two byte arguments, thiscall). */
void CC_THISCALL S4R_CVehicleInfoMgr_Init(game::info::CVehicleInfoMgr *self, uint8_t force, uint8_t loadFile);

/* Hook entry point: the XML loader 0x0046C810 (thiscall, no arguments, ret 0). */
void CC_THISCALL S4R_CVehicleInfoMgr_LoadXml(game::info::CVehicleInfoMgr *self);

#endif
