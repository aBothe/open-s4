/* game/info/CAddVehicleBarInfo.hpp - the info record CAddVehicleBarInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007945c0.
   Vtable 0x005d751c (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9590), constructor 0x004a9570.
   Side bar entry 'add vehicle'. Registered as the target of a logic command by 0x4AD000 (thunk 0x426AB0, which passes this record as the first argument to CWorkshopBuildingRole::FillVehicleBarInfo, 0x443A40). 0x7945C0 is also the end bound of a 2-byte table loop in 0x52E060. */
#ifndef S4R_CADDVEHICLEBARINFO_HPP
#define S4R_CADDVEHICLEBARINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CAddVehicleBarInfo final : public CInfoExchange {
public:
    /* The object at 0x007945c0 (a global of the original; the accessor is the only place of its address). */
    static CAddVehicleBarInfo &Instance() { return *reinterpret_cast<CAddVehicleBarInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a9590: mov eax, 0x14). */
    static constexpr uint32_t kSize = 0x14;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 3;
    /* the DLL storage of the object (0x7945C0 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a9570): clears the first data dword and stores the vtable at +0. */
    CAddVehicleBarInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    /* one vehicle of the bar, filled by CWorkshopBuildingRole::FillVehicleBarInfo */
    struct Entry {
        uint8_t kind;   /* +0: the vehicle kind */
        uint8_t count;  /* +1: the workshop's byte for the kind */
        uint8_t boards;   /* +2: the vehicle type's Boards (its boards; the LoadXml "Boards" child) */
        uint8_t ironbars; /* +3: the vehicle type's Ironbars (its ironbars; the LoadXml "Ironbars" child) */
    };
    Entry entries[3];      /* +0x8 */
};

static_assert(sizeof(CAddVehicleBarInfo) == CAddVehicleBarInfo::kSize, "CAddVehicleBarInfo: size");
static_assert(offsetof(CAddVehicleBarInfo, kind) == 0x4, "CAddVehicleBarInfo::kind");

} /* namespace game::info */


#endif
