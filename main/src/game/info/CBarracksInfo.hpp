/* game/info/CBarracksInfo.hpp - the info record CBarracksInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794230.
   Vtable 0x005d73f0 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8f40), constructor 0x004a8f20.
   Barracks info record. Its address is the data word of an event built in the function around 0x41E361 and posted to the engine at 0xA32A10 when that is set. */
#ifndef S4R_CBARRACKSINFO_HPP
#define S4R_CBARRACKSINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CBarracksInfo final : public CBuildingInfo {
public:
    /* The object at 0x00794230 (a global of the original; the accessor is the only place of its address). */
    static CBarracksInfo &Instance() { return *reinterpret_cast<CBarracksInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a8f40: mov eax, 0x20). */
    static constexpr uint32_t kSize = 0x20;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 4;
    /* the DLL storage of the object (0x794230 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a8f20): clears the first data dword and stores the vtable at +0. */
    CBarracksInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
    uint8_t bytes08[0x18];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CBarracksInfo) == CBarracksInfo::kSize, "CBarracksInfo: size");
static_assert(offsetof(CBarracksInfo, kind) == 0x4, "CBarracksInfo::kind");

} /* namespace game::info */


#endif
