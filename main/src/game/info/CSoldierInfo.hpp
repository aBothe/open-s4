/* game/info/CSoldierInfo.hpp - the info record CSoldierInfo (RTTI; vtable 0x005D7408, object 0x00794A20, record size 0x98).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A8FC0,
   rebuilt in CSoldierInfo.cpp as S4R_CSoldierInfo_GetSize. The constructor 0x004A8FA0 is rebuilt as CSoldierInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8F90. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (CInputProcessor::DispatchSelectedKind); the constructor store at 0x004A8FAA.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSOLDIERINFO_HPP
#define S4R_CSOLDIERINFO_HPP

#include "game/GuiPercentRow.hpp"
#include "msvc6.h"
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CSoldierInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CSoldierInfo_GetSize). */
    static constexpr uint32_t kSize = 0x98;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 27;
    /* the DLL storage of the object (0x794A20 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794A20. */
    static CSoldierInfo &Instance() { return *reinterpret_cast<CSoldierInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A8FA0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CSoldierInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* 0x457970 (cdecl, the record and a second argument, ret 0; returns eax): the command of the settler-kind selection for this record.
       Calls slot 0 (Reset), then counts the selected ids (0x794C0C..0x794C10, 2 bytes each). The original stores that count over the
       first argument's stack slot; the event tests the second one, the panel flag (0x25C when set, else 0x25A). Each selected object of kind 1 whose
       type is 0x1D..0x3F adds its amount to one of the record's 12-byte blocks, then the record's +0x8C, +0x90 and +0x94 are set. The SEH
       frame of the original is not reproduced. */
    static uint32_t Command(CSoldierInfo *record, uint32_t flag);

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    game::GuiPercentRow leftRows[3];   /* +0x08: the columns of dialog 0x2D */
    game::GuiPercentRow middleRows[3]; /* +0x2C */
    game::GuiPercentRow rightRows[3];  /* +0x50 */
    game::GuiPercentRow fixedRowA;     /* +0x74 */
    game::GuiPercentRow fixedRowB;     /* +0x80 */
    int32_t value8C;                   /* +0x8C */
    int32_t value90;                   /* +0x90 */
    int32_t value94;                   /* +0x94 */

    /* the eleven rows from leftRows to fixedRowB (+0x08 to +0x8C) as one list; the index is not range checked */
    game::GuiPercentRow &RowAt(uint32_t index) { return (leftRows + 0)[index]; }
};

static_assert(sizeof(CSoldierInfo) == CSoldierInfo::kSize, "CSoldierInfo is 0x98 bytes");
static_assert(offsetof(CSoldierInfo, leftRows) == 0x08, "CSoldierInfo::leftRows");
static_assert(offsetof(CSoldierInfo, middleRows) == 0x2C, "CSoldierInfo::middleRows");
static_assert(offsetof(CSoldierInfo, rightRows) == 0x50, "CSoldierInfo::rightRows");
static_assert(offsetof(CSoldierInfo, fixedRowA) == 0x74, "CSoldierInfo::fixedRowA");
static_assert(offsetof(CSoldierInfo, value8C) == 0x8C, "CSoldierInfo::value8C");
static_assert(offsetof(CSoldierInfo, value94) == 0x94, "CSoldierInfo::value94");
static_assert(offsetof(CSoldierInfo, firstDword) == 0x04, "CSoldierInfo: +0x04");

} /* namespace game::info */

uint32_t CC_CDECL S4R_CSoldierInfo_Command457970(game::info::CSoldierInfo *record, uint32_t flag); /* 0x457970 */

#endif
