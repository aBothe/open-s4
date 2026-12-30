/* game/info/CSettlerProductionInfo.hpp - the info record CSettlerProductionInfo (RTTI; vtable 0x005D745C, object 0x00794108, record size 0xA0).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A9180,
   rebuilt in CSettlerProductionInfo.cpp as S4R_CSettlerProductionInfo_GetSize. The constructor 0x004A9160 is rebuilt as CSettlerProductionInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9150. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (CInputProcessor::RegisterSettlerProductionInfo); the constructor store at 0x004A916A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSETTLERPRODUCTIONINFO_HPP
#define S4R_CSETTLERPRODUCTIONINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CSettlerProductionInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CSettlerProductionInfo_GetSize). */
    static constexpr uint32_t kSize = 0xA0;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 24;
    /* the DLL storage of the object (0x794108 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794108. */
    static CSettlerProductionInfo &Instance() { return *reinterpret_cast<CSettlerProductionInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A9160 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CSettlerProductionInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* 0x457620 (cdecl, the record and the flag byte, ret 0; returns eax): the command the logic table runs for this record. Calls slot 0
       (Reset), then fills the record from the cursor object (0x458000) when it belongs to the local player: a loop over five keys
       (0x30, 0x32, 0x31, 0x2E, 0x2F) of 0x18-byte blocks, and the flag bytes of the blocks. Sends the event 0x25C (flag set) or 0x25A with
       the record as lParam. The SEH frame of the original is not reproduced. */
    static uint32_t Command(CSettlerProductionInfo *record, uint32_t flag);

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    /* one record: the row of dialog 0x1E it fills depends on the kind (0x2E to 0x32); the meaning of the values is not known */
    struct Record {
        int32_t kind;      /* +0x00 */
        int32_t value1;    /* +0x04 */
        int32_t value2;    /* +0x08 */
        uint8_t flag;      /* +0x0C: picks the image of the row's button */
        uint8_t pad0D[3];
        int32_t value3;    /* +0x10 */
        int32_t unknown14; /* +0x14 */
    };
    static_assert(sizeof(Record) == 0x18, "CSettlerProductionInfo::Record");

    Record records[6];      /* +0x08 */
    int32_t total;          /* +0x98 */
    uint8_t buttonsEnabled; /* +0x9C */
    uint8_t unnamed9D[3];
};

static_assert(sizeof(CSettlerProductionInfo) == CSettlerProductionInfo::kSize, "CSettlerProductionInfo is 0xA0 bytes");
static_assert(offsetof(CSettlerProductionInfo, records) == 0x08, "CSettlerProductionInfo::records");
static_assert(offsetof(CSettlerProductionInfo, total) == 0x98, "CSettlerProductionInfo::total");
static_assert(offsetof(CSettlerProductionInfo, buttonsEnabled) == 0x9C, "CSettlerProductionInfo::buttonsEnabled");
static_assert(offsetof(CSettlerProductionInfo, firstDword) == 0x04, "CSettlerProductionInfo: +0x04");

} /* namespace game::info */

uint32_t CC_CDECL S4R_CSettlerProductionInfo_Command457620(game::info::CSettlerProductionInfo *record, uint32_t flag); /* 0x457620 */

#endif
