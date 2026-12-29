/* game/info/CVehicleInfoMgr.hpp - the vehicle info manager CVehicleInfoMgr (the exe's vtable 0x005CB158; no object of its own is decoded).
   Its vtable slot 0 is the init 0x0046C790, rebuilt here as the virtual CVehicleInfoMgr::Init. The slots after it of that vtable hold
   values (1, 1, 1, 8, 16, 16, 16, 1), not code; no source reads them, so the class declares only Init. The init fills the 92-byte
   record table at 0x007320C8 (30 records of 23 dwords, 0x2B2 dwords in all) from the list at 0x005CB058 (12-byte nodes: d at +0, c at
   +4, a record pointer p at +8, the list ends at a null p), and loads GameData\VehicleInfo.xml through LoadXml (0x0046C810, rebuilt
   in CVehicleInfoMgr_LoadXml.cpp). The init's done-flag is the byte at 0x00732B98.
   The object is the DLL variable behind Instance(): its vtable pointer is the compiler's, and the exe's 0x732B94 is a moved global
   (engine/MovedGlobals.cpp). */
#ifndef S4R_CVEHICLEINFOMGR_HPP
#define S4R_CVEHICLEINFOMGR_HPP

#include "msvc6.h"

/* hook thunk of game::info::CVehicleInfoMgr::SetVtableOnly (0x0046CDF0) */
void CC_CDECL S4R_CVehicleInfoMgr_SetVtableOnly();

namespace game::info {

class CVehicleInfoMgr {
public:
    /* 0x0046CDF0 (cdecl, no arguments; ret 0): constructs the global object (Instance), which stores its vtable pointer and nothing
       else */
    static void SetVtableOnly();
    /* the global object: the DLL variable of CVehicleInfoMgr.cpp (zero-filled until SetVtableOnly constructs it) */
    static CVehicleInfoMgr &Instance();

    /* The record table: 0x2B2 dwords at 0x007320C8. A record is 23 dwords (92 bytes) at index d + 6*c (the same index that
       CVehicle uses: word0C + 6 * static_cast<unsigned>(Race())). */
    static constexpr uint32_t kTableDwords = 0x2B2;
    /* The record size in dwords; the copied record also gets a byte 1 at its offset 0x58. */
    static constexpr uint32_t kRecordDwords = 0x17;
    /* The done flag of the init: 1 once the table has been filled. */
    static uint8_t &Flag() { static uint8_t flag; return flag; } /* 0x732B98 */
    /* The list of record sources: 12-byte nodes starting at 0x005CB058. */
    static inline const uint32_t kListAddr = 0x005CB058u;

    /* 0x0046C790 (thiscall, two byte arguments; ret 8), virtual slot 0: force (nonzero: refill even when the flag is set) and loadFile
       (nonzero: skip the XML load). With force zero and the flag set, it returns at once. Otherwise it sets the flag, clears the table,
       copies every list record into it, and, unless loadFile is nonzero, calls LoadXml on this. */
    virtual void Init(uint8_t force, uint8_t loadFile);

    /* 0x0046C810 (thiscall, no arguments; ret 0): reads GameData\VehicleInfo.xml and fills the record table from its types and
       their children. See CVehicleInfoMgr_LoadXml.cpp for the steps and the catch of the parser's exception. */
    void LoadXml();
};

static_assert(sizeof(CVehicleInfoMgr) == 4, "CVehicleInfoMgr: the vtable pointer only");
static_assert(CVehicleInfoMgr::kRecordDwords * 4 == 0x5C, "CVehicleInfoMgr: a record is 92 bytes");
static_assert(CVehicleInfoMgr::kTableDwords == 0x2B2, "CVehicleInfoMgr: the table is 0x2B2 dwords");

} /* namespace game::info */

/* Hook entry point: the init 0x0046C790 (two byte arguments, thiscall). */
void CC_THISCALL S4R_CVehicleInfoMgr_Init(game::info::CVehicleInfoMgr *self, uint8_t force, uint8_t loadFile);

/* Hook entry point: the XML loader 0x0046C810 (thiscall, no arguments, ret 0). */
void CC_THISCALL S4R_CVehicleInfoMgr_LoadXml(game::info::CVehicleInfoMgr *self);

#endif
