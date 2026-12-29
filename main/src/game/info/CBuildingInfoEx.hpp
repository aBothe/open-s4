/* game/info/CBuildingInfoEx.hpp - the info record CBuildingInfoEx (RTTI), a fixed-address object of S4_Main.exe at 0x00794648.
   Vtable 0x005d7390 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8d40), constructor 0x004a8d20.
   Building info record (extended). Its address is the data word of five events built in 0x41EAE4, 0x42FC0E, 0x431056, 0x437A46 and 0x439247 (CEvn_Event vtable 0x5C10A8 in the last two). */
#ifndef S4R_CBUILDINGINFOEX_HPP
#define S4R_CBUILDINGINFOEX_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CBuildingInfoEx final : public CBuildingInfo {
public:
    /* The object at 0x00794648 (a global of the original; the accessor is the only place of its address). */
    static CBuildingInfoEx &Instance() { return *reinterpret_cast<CBuildingInfoEx *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a8d40: mov eax, 0x14). */
    static constexpr uint32_t kSize = 0x14;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 5;
    /* the DLL storage of the object (0x794648 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a8d20): clears the first data dword and stores the vtable at +0. */
    CBuildingInfoEx();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    uint8_t bytes08[0xc];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CBuildingInfoEx) == CBuildingInfoEx::kSize, "CBuildingInfoEx: size");
static_assert(offsetof(CBuildingInfoEx, kind) == 0x4, "CBuildingInfoEx::kind");

} /* namespace game::info */


#endif
