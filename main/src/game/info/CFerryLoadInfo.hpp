/* game/info/CFerryLoadInfo.hpp - the info record CFerryLoadInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007945d8.
   Vtable 0x005d7438 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a90c0), constructor 0x004a90a0.
   Ferry load info record. 0x528650 (the in-game labels) reads its twelve dwords from +8 to +0x37: three loops over them write the numbers of the labels (text ids 0x2A, the label tables at 0x5F9EC8, 0x5F9EF0 and 0x5F9F18). Its address is also the data word of an event built near 0x4666F4. */
#ifndef S4R_CFERRYLOADINFO_HPP
#define S4R_CFERRYLOADINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CFerryLoadInfo final : public CInfoExchange {
public:
    /* The object at 0x007945d8 (a global of the original; the accessor is the only place of its address). */
    static CFerryLoadInfo &Instance() { return *reinterpret_cast<CFerryLoadInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a90c0: mov eax, 0x38). */
    static constexpr uint32_t kSize = 0x38;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 10;
    /* the DLL storage of the object (0x7945D8 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a90a0): clears the first data dword and stores the vtable at +0. */
    CFerryLoadInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    uint32_t values[12];  /* +0x8: the twelve numbers shown by the labels of 0x528650 (+8..+0x18, +0x1C..+0x2C, +0x30..+0x34); the writer is not identified */
};

static_assert(sizeof(CFerryLoadInfo) == CFerryLoadInfo::kSize, "CFerryLoadInfo: size");
static_assert(offsetof(CFerryLoadInfo, kind) == 0x4, "CFerryLoadInfo::kind");
static_assert(offsetof(CFerryLoadInfo, values) == 0x8, "CFerryLoadInfo::values");

} /* namespace game::info */


#endif
