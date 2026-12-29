/* game/info/CEyeCatcherBarInfo.hpp - the info record CEyeCatcherBarInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007943e0.
   Vtable 0x005d7504 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9510), constructor 0x004a94f0.
   Eye catcher bar: twelve entries of 16 bytes from +8. S4R_LogicRecordCommand426990 (0x426990) (called by 0x4ACF00 with this record as its argument) fills each non-zero entry from the id in its first dword and sets +4 to 0x1B; the event at 0x55B49A carries the record too. */
#ifndef S4R_CEYECATCHERBARINFO_HPP
#define S4R_CEYECATCHERBARINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CEyeCatcherBarInfo final : public CInfoExchange {
public:
    /* The object at 0x007943e0 (a global of the original; the accessor is the only place of its address). */
    static CEyeCatcherBarInfo &Instance() { return *reinterpret_cast<CEyeCatcherBarInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a9510: mov eax, 0xc8). */
    static constexpr uint32_t kSize = 0xc8;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 9;
    /* the DLL storage of the object (0x7943E0 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a94f0): clears the first data dword and stores the vtable at +0. */
    CEyeCatcherBarInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    struct Entry {
        uint32_t id;      /* +0: the id of the entry (the key of S4R_LogicRecordCommand426990 (0x426990); zero: the entry is skipped) */
        uint32_t finishedCount;             /* +4: CBuildingLists::CountOf (0x4261D0)(player, id, 1), the finished count (shown as "%u") */
        uint32_t underConstructionCount;    /* +8: CBuildingLists::CountOf (0x4261D0)(player, id, 0), the under-construction count (shown as "+%u") */
        uint8_t firstDisplayedValue;   /* +0xC: byte 3 of the table entry at 0x68CFB0 + index * 0x350 (shown by S4R_SetEyeCatcherFlagTexts) */
        uint8_t secondDisplayedValue;  /* +0xD: byte 2 of the same table entry */
        uint8_t thirdDisplayedValue;   /* +0xE: byte of the table at 0x68CFB4 + index * 0xD4 */
        uint8_t pad0F;    /* +0xF: not written */
    };
    static_assert(sizeof(Entry) == 0x10, "CEyeCatcherBarInfo::Entry");

    /* +0x4: the record's kind, a constant (0x1B) that S4R_LogicRecordCommand426990 (0x426990) stores after the fill (the
       dialog 0x0C command block writes the same constant at 0x7943E4); the reader was not found. */
    uint32_t kind;
    Entry entries[12];  /* +0x8: twelve entries (see the Entry struct) */
};

static_assert(sizeof(CEyeCatcherBarInfo) == CEyeCatcherBarInfo::kSize, "CEyeCatcherBarInfo: size");
static_assert(offsetof(CEyeCatcherBarInfo, kind) == 0x4, "CEyeCatcherBarInfo::kind");
static_assert(offsetof(CEyeCatcherBarInfo, entries) == 0x8, "CEyeCatcherBarInfo::entries");

} /* namespace game::info */


#endif
