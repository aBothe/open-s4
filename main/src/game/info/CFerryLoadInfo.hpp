/* game/info/CFerryLoadInfo.hpp - the info record CFerryLoadInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007945d8.
   Vtable 0x005d7438 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a90c0), constructor 0x004a90a0.
   Ferry load info record. 0x528650 (the in-game labels) reads its twelve dwords from +8 to +0x37: three loops over them write the numbers of the labels (text ids 0x2A, the label tables at 0x5F9EC8, 0x5F9EF0 and 0x5F9F18). Its address is also the data word of an event built near 0x4666F4. */
#ifndef S4R_CFERRYLOADINFO_HPP
#define S4R_CFERRYLOADINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CFerryLoadInfo : public CInfoRecord {
public:
    /* The object at 0x007945d8 (a global of the original; the accessor is the only place of its address). */
    static CFerryLoadInfo &Instance() { return s_instance; }
    static CFerryLoadInfo s_instance; /* 0x7945D8 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d7438u;
    /* The size of the record: slot 1 returns it (0x004a90c0: mov eax, 0x38). */
    static constexpr uint32_t kSize = 0x38;

    /* The constructor (0x004a90a0): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    uint32_t values[12];  /* +0x8: the twelve numbers shown by the labels of 0x528650 (+8..+0x18, +0x1C..+0x2C, +0x30..+0x34); the writer is not identified */
};

static_assert(sizeof(CFerryLoadInfo) == CFerryLoadInfo::kSize, "CFerryLoadInfo: size");
static_assert(offsetof(CFerryLoadInfo, kind) == 0x4, "CFerryLoadInfo::kind");
static_assert(offsetof(CFerryLoadInfo, values) == 0x8, "CFerryLoadInfo::values");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a90a0) and the slot 1 size function (0x004a90c0). */
void S4R_CFerryLoadInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CFerryLoadInfo_GetSize(game::info::CFerryLoadInfo *self);

#endif
