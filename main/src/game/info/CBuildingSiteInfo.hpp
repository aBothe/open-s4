/* game/info/CBuildingSiteInfo.hpp - the info record CBuildingSiteInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794af0.
   Vtable 0x005d739c (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8d80), constructor 0x004a8d60.
   Building site info record. Its address is the data word of an event built in 0x42D8BA (posted like the others). */
#ifndef S4R_CBUILDINGSITEINFO_HPP
#define S4R_CBUILDINGSITEINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CBuildingSiteInfo final : public CBuildingInfo {
public:
    /* The object at 0x00794af0 (a global of the original; the accessor is the only place of its address). */
    static CBuildingSiteInfo &Instance() { return *reinterpret_cast<CBuildingSiteInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a8d80: mov eax, 0x24). */
    static constexpr uint32_t kSize = 0x24;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 6;
    /* the DLL storage of the object (0x794AF0 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a8d60): clears the first data dword and stores the vtable at +0. */
    CBuildingSiteInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    uint8_t bytes08[0x1c];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CBuildingSiteInfo) == CBuildingSiteInfo::kSize, "CBuildingSiteInfo: size");
static_assert(offsetof(CBuildingSiteInfo, kind) == 0x4, "CBuildingSiteInfo::kind");

} /* namespace game::info */


#endif
