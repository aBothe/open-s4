/* game/info/CAddSoldierSideBarInfo.hpp - the info record CAddSoldierSideBarInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007940f0.
   Vtable 0x005d74c8 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a93d0), constructor 0x004a93b0.
   Side bar entry 'add soldier'. Registered as the target of a logic command by 0x4ACD20 (thunk 0x4268D0, which passes this record as the first argument to 0x41E0B0). */
#ifndef S4R_CADDSOLDIERSIDEBARINFO_HPP
#define S4R_CADDSOLDIERSIDEBARINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CAddSoldierSideBarInfo final : public CInfoExchange {
public:
    /* The object at 0x007940f0 (a global of the original; the accessor is the only place of its address). */
    static CAddSoldierSideBarInfo &Instance() { return *reinterpret_cast<CAddSoldierSideBarInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a93d0: mov eax, 0x18). */
    static constexpr uint32_t kSize = 0x18;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 1;
    /* the DLL storage of the object (0x7940F0 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a93b0): clears the first data dword and stores the vtable at +0. */
    CAddSoldierSideBarInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
    /* +0x8: the signed counts of dialog 0x30, three rows of three groups; the meaning is not known */
    int8_t countsFirst[3];
    int8_t countsSecond[3];
    int8_t countsThird[3];
    int8_t countFlag;    /* +0x11: the count of control 0x9F */
    uint8_t unnamed12[2];
    uint32_t total;      /* +0x14: the value of control 0xA7 */
};

static_assert(sizeof(CAddSoldierSideBarInfo) == CAddSoldierSideBarInfo::kSize, "CAddSoldierSideBarInfo: size");
static_assert(offsetof(CAddSoldierSideBarInfo, countsFirst) == 0x08, "CAddSoldierSideBarInfo::countsFirst");
static_assert(offsetof(CAddSoldierSideBarInfo, countsThird) == 0x0E, "CAddSoldierSideBarInfo::countsThird");
static_assert(offsetof(CAddSoldierSideBarInfo, countFlag) == 0x11, "CAddSoldierSideBarInfo::countFlag");
static_assert(offsetof(CAddSoldierSideBarInfo, total) == 0x14, "CAddSoldierSideBarInfo::total");
static_assert(offsetof(CAddSoldierSideBarInfo, kind) == 0x4, "CAddSoldierSideBarInfo::kind");

} /* namespace game::info */


#endif
