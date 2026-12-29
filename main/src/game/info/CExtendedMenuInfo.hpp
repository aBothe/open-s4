/* game/info/CExtendedMenuInfo.hpp - the info record CExtendedMenuInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794610.
   Vtable 0x005d74a4 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9310), constructor 0x004a92f0.
   Statistics of the current player for the extended menu. S4R_PlayerStatSums4BA360 (0x4BA360) calls Reset on it through the vtable (slot 0), fills +8..+0x30 from the statistics (names stat08..stat30 are by the derivation in the comment of each field), writes 0x25 to +4 and posts an event. The label loop of 0x528650 ends at this address (its numbers are in CFerryLoadInfo). */
#ifndef S4R_CEXTENDEDMENUINFO_HPP
#define S4R_CEXTENDEDMENUINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CExtendedMenuInfo final : public CInfoExchange {
public:
    /* The object at 0x00794610 (a global of the original; the accessor is the only place of its address). */
    static CExtendedMenuInfo &Instance() { return *reinterpret_cast<CExtendedMenuInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a9310: mov eax, 0x34). */
    static constexpr uint32_t kSize = 0x34;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 8;
    /* the DLL storage of the object (0x794610 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a92f0): clears the first data dword and stores the vtable at +0. */
    CExtendedMenuInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x4: the record's kind, a constant (0x25) that S4R_PlayerStatSums4BA360 (0x4BA360) stores after the fill, before the event
       that carries the record (the store is at 0x794614 in CGoodsStatisticInfo.cpp); the reader was not found. */
    uint32_t kind;
    uint32_t stat08;  /* +0x8: S4R_PlayerStatSums4BA360 (0x4BA360): a sum over the statistic objects (CEcoSector::Word24 (0x49A900)) minus their field +0x20 */
    uint32_t stat0C;  /* +0xc: S4R_PlayerStatSums4BA360 (0x4BA360): CEcoSectorManager::Value (0x4A1620)(player) */
    uint32_t stat10;  /* +0x10: S4R_PlayerStatSums4BA360 (0x4BA360): CStatistic::KindCount (0x4B8F00)(player, 7) */
    uint32_t stat14;  /* +0x14: S4R_PlayerStatSums4BA360 (0x4BA360): CStatistic::KindCount (0x4B8F00)(player, 0x20) */
    uint32_t stat18;  /* +0x18: S4R_PlayerStatSums4BA360 (0x4BA360): CStatistic::KindCount (0x4B8F00)(player, 0x0E) */
    uint32_t stat1C;  /* +0x1c: S4R_PlayerStatSums4BA360 (0x4BA360): sum of CStatistic::KindCount (0x4B8F00)(player, k) for k = 0x26, 0x22, 8, 6, 5 */
    uint32_t stat20;  /* +0x20: S4R_PlayerStatSums4BA360 (0x4BA360): sum of CStatistic::KindCount (0x4B8F00)(player, k) for k = 0x18, 0x0B, 9 */
    uint32_t stat24;  /* +0x24: S4R_PlayerStatSums4BA360 (0x4BA360): sum of 17 dwords of the player's block (stride 0x10C at 0x72CE4C) */
    uint32_t stat28;  /* +0x28: S4R_PlayerStatSums4BA360 (0x4BA360): player's word +0xBC4 (stride 0x1128) * 100 >> 8 */
    uint32_t stat2C;  /* +0x2c: S4R_PlayerStatSums4BA360 (0x4BA360): player's word +0xBC0 (stride 0x1128) * 100 >> 8 */
    uint32_t stat30;  /* +0x30: S4R_PlayerStatSums4BA360 (0x4BA360): CStatistic::PlayerWord1064 (0x4B9B70)(player) */
};

static_assert(sizeof(CExtendedMenuInfo) == CExtendedMenuInfo::kSize, "CExtendedMenuInfo: size");
static_assert(offsetof(CExtendedMenuInfo, kind) == 0x4, "CExtendedMenuInfo::kind");
static_assert(offsetof(CExtendedMenuInfo, stat08) == 0x8, "CExtendedMenuInfo::stat08");
static_assert(offsetof(CExtendedMenuInfo, stat0C) == 0xc, "CExtendedMenuInfo::stat0C");
static_assert(offsetof(CExtendedMenuInfo, stat10) == 0x10, "CExtendedMenuInfo::stat10");
static_assert(offsetof(CExtendedMenuInfo, stat14) == 0x14, "CExtendedMenuInfo::stat14");
static_assert(offsetof(CExtendedMenuInfo, stat18) == 0x18, "CExtendedMenuInfo::stat18");
static_assert(offsetof(CExtendedMenuInfo, stat1C) == 0x1c, "CExtendedMenuInfo::stat1C");
static_assert(offsetof(CExtendedMenuInfo, stat20) == 0x20, "CExtendedMenuInfo::stat20");
static_assert(offsetof(CExtendedMenuInfo, stat24) == 0x24, "CExtendedMenuInfo::stat24");
static_assert(offsetof(CExtendedMenuInfo, stat28) == 0x28, "CExtendedMenuInfo::stat28");
static_assert(offsetof(CExtendedMenuInfo, stat2C) == 0x2c, "CExtendedMenuInfo::stat2C");
static_assert(offsetof(CExtendedMenuInfo, stat30) == 0x30, "CExtendedMenuInfo::stat30");

} /* namespace game::info */


#endif
