/* game/info/CBuildingSiteInfo.hpp - the info record CBuildingSiteInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794af0.
   Vtable 0x005d739c (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8d80), constructor 0x004a8d60.
   Building site info record. Its address is the data word of an event built in 0x42D8BA (posted like the others). */
#ifndef S4R_CBUILDINGSITEINFO_HPP
#define S4R_CBUILDINGSITEINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CBuildingSiteInfo : public CInfoRecord {
public:
    /* The object at 0x00794af0 (a global of the original; the accessor is the only place of its address). */
    static CBuildingSiteInfo &Instance() { return s_instance; }
    static CBuildingSiteInfo s_instance; /* 0x794AF0 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d739cu;
    /* The size of the record: slot 1 returns it (0x004a8d80: mov eax, 0x24). */
    static constexpr uint32_t kSize = 0x24;

    /* The constructor (0x004a8d60): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    uint8_t bytes08[0x1c];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CBuildingSiteInfo) == CBuildingSiteInfo::kSize, "CBuildingSiteInfo: size");
static_assert(offsetof(CBuildingSiteInfo, kind) == 0x4, "CBuildingSiteInfo::kind");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a8d60) and the slot 1 size function (0x004a8d80). */
void S4R_CBuildingSiteInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CBuildingSiteInfo_GetSize(game::info::CBuildingSiteInfo *self);

#endif
