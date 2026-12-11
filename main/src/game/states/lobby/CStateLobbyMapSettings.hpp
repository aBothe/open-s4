/* game/states/lobby/CStateLobbyMapSettings.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOBBYMAPSETTINGS_HPP
#define S4R_CSTATELOBBYMAPSETTINGS_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The map settings of a multiplayer game (RTTI CStateLobbyMapSettings, vtable 0x5D9640, the 0x14-byte object of the
 * factory 0x4D18F0). Rebuilt: the factory 0x4D18F0, the ctor 0x4D1950, the deleting dtor 0x4D1D70, the dtor 0x4D1D90,
 * Run 0x4D2620, Open 0x4D3190, the map list clear 0x4D2530 and the list entry dtor 0x4D2580.
 * Not rebuilt: HandleEvent 0x4D2690 (slot 2 of the vtable, the original runs) and the map scanner 0x4D1DF0 (the ctor
 * calls it by address). The list (1000 slots from 0x7B778C) holds the maps found by the scanner; the list is freed by
 * the dtor. */
namespace game::states::lobby {

/* one entry of the map list (0x58 bytes, from the scanner's new(0x58)). The three strings are released by the list
 * clear; the meaning of the strings and of the words between them is not verified (the scanner is not rebuilt). */
struct CMapEntry {
    msvc6::MsvcString strA;   /* +0x00 (the ptr at +0x04) */
    msvc6::MsvcString strB;   /* +0x10 (the ptr at +0x14) */
    uint8_t           raw20[0x28]; /* +0x20 .. +0x47: words and bytes, written by the scanner (not verified) */
    msvc6::MsvcString strC;   /* +0x48 (the ptr at +0x4C) */
};
static_assert(sizeof(msvc6::MsvcString) == 0x10, "MsvcString is the 16-byte std::string header");
static_assert(sizeof(CMapEntry) == 0x58, "CMapEntry is 0x58 bytes");
static_assert(offsetof(CMapEntry, strB) == 0x10, "CMapEntry::strB");
static_assert(offsetof(CMapEntry, strC) == 0x48, "CMapEntry::strC");

class CStateLobbyMapSettings : public ::game::states::CGameState {
public:
    static const int LIST_SLOTS = 1000;        /* the list at 0x7B778C: 1000 pointers (0xFA0 bytes) */
    explicit CStateLobbyMapSettings(int flag); /* 0x4d1950 (the factory passes the flag; the low byte is kept) */
    ~CStateLobbyMapSettings() override;        /* 0x4d1d90 (deleting: 0x4d1d70) */
    bool Run() override;                       /* 0x4d2620 */
    void Open();                               /* 0x4d3190: OpenDialog(3 or 0x12, 0x53DC40) */
    static void ClearEntries();                /* 0x4d2530: frees the list and zeroes its count and cursor */
    static void FreeEntry(CMapEntry *e);       /* 0x4d2580: the entry's three strings (the entry itself is freed by the caller) */
    static ::game::states::CGameState *CC_CDECL Create(int flag); /* 0x4d18f0 */

    uint8_t  flag;       /* +0x04: the flag the factory passes (0 or not) */
    uint32_t word08;     /* +0x08: 0 (the ctor) */
    uint8_t  byte0C;     /* +0x0C: 1 (the ctor) */
    int      dialogId;   /* +0x10: 3 when the flag is set, 0x12 otherwise (set by Open, read by the dtor) */
};
/* the member offsets (flag +0x04, word08 +0x08, byte0C +0x0C, dialogId +0x10) are not asserted: offsetof is not
 * defined for the class (it has the base's virtual functions), the fields are in the comments above */
static_assert(sizeof(CStateLobbyMapSettings) == 0x14, "CStateLobbyMapSettings is the 0x14-byte object of the factory");
}

/* hook entry points (original addresses in the comments); the thiscall ones take the state in ECX */
::game::states::lobby::CStateLobbyMapSettings *CC_THISCALL S4R_CStateLobbyMapSettings_ctor(::game::states::lobby::CStateLobbyMapSettings *self, int flag); /* 0x4d1950 */
::game::states::lobby::CStateLobbyMapSettings *CC_THISCALL S4R_CStateLobbyMapSettings_DeletingDtor(::game::states::lobby::CStateLobbyMapSettings *self, int flags); /* 0x4d1d70 */
void CC_THISCALL S4R_CStateLobbyMapSettings_dtor(::game::states::lobby::CStateLobbyMapSettings *self);   /* 0x4d1d90 */
bool CC_THISCALL S4R_CStateLobbyMapSettings_Run(::game::states::lobby::CStateLobbyMapSettings *self);    /* 0x4d2620 */
void CC_THISCALL S4R_CStateLobbyMapSettings_Open(::game::states::lobby::CStateLobbyMapSettings *self);   /* 0x4d3190 */
void CC_THISCALL S4R_CStateLobbyMapSettings_ClearEntries(::game::states::lobby::CStateLobbyMapSettings *self); /* 0x4d2530 */
void CC_THISCALL S4R_CStateLobbyMapSettings_FreeEntry(::game::states::lobby::CMapEntry *e);            /* 0x4d2580 */

#endif
