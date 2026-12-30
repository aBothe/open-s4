/* game/info/CAddToolSideBarInfo.hpp - the info record CAddToolSideBarInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794a10.
   Vtable 0x005d74d4 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9410), constructor 0x004a93f0.
   Side bar entry 'add tool'. Registered as the target of a logic command by 0x4ACD70 (thunk 0x4268F0, which passes this record as the first argument to 0x436E20). 0x794A10 is also the end bound of the economy row loop in 0x4BA690. */
#ifndef S4R_CADDTOOLSIDEBARINFO_HPP
#define S4R_CADDTOOLSIDEBARINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CAddToolSideBarInfo final : public CInfoExchange {
public:
    /* The object at 0x00794a10 (a global of the original; the accessor is the only place of its address). */
    static CAddToolSideBarInfo &Instance() { return *reinterpret_cast<CAddToolSideBarInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a9410: mov eax, 0x10). */
    static constexpr uint32_t kSize = 0x10;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 2;
    /* the DLL storage of the object (0x794A10 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a93f0): clears the first data dword and stores the vtable at +0. */
    CAddToolSideBarInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
    int8_t counts[8]; /* +0x8: the signed counts that dialog 0x2F shows on its controls 0xEA..0xF0 */
};

static_assert(sizeof(CAddToolSideBarInfo) == CAddToolSideBarInfo::kSize, "CAddToolSideBarInfo: size");
static_assert(offsetof(CAddToolSideBarInfo, counts) == 0x08, "CAddToolSideBarInfo::counts");
static_assert(offsetof(CAddToolSideBarInfo, kind) == 0x4, "CAddToolSideBarInfo::kind");

} /* namespace game::info */


#endif
