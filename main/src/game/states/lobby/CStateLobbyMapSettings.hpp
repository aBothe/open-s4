/* game/states/lobby/CStateLobbyMapSettings.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOBBYMAPSETTINGS_HPP
#define S4R_CSTATELOBBYMAPSETTINGS_HPP

#include "game/LobbyScreenState.hpp"
#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "game/states/lobby/CMapEntry.hpp"
#include "game/GuiRefreshRandomMapParameters.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"

/* The map settings of a multiplayer game (RTTI CStateLobbyMapSettings, vtable 0x5D9640, the 0x14-byte object of the
 * factory 0x4D18F0). Rebuilt: the factory 0x4D18F0, the ctor 0x4D1950, the deleting dtor 0x4D1D70, the dtor 0x4D1D90,
 * Run 0x4D2620, Open 0x4D3190, the map list clear 0x4D2530 and the list entry dtor 0x4D2580.
 * Also rebuilt: the map scanner ScanMaps 0x4D1DF0 (the ctor calls it), the selection SelectEntry 0x4D31C0 and the list
 * refresh RefreshEntries 0x4D3710 and the event handler HandleEvent 0x4D2690 (slot 2 of the vtable; CStateLobbyMapSettings_Events.cpp).
 * The list (1000 slots from 0x7B778C) holds the maps found by the scanner; the list is freed by the dtor. */
namespace game::states::lobby {

static_assert(sizeof(msvc6::MsvcString) == 0x10, "MsvcString is the 16-byte std::string header");

class CStateLobbyMapSettings : public ::game::states::CGameState {
public:

    static CMapEntry ** Entries() { return reinterpret_cast<CMapEntry **>(::game::LobbyScreenState::Instance().mapEntries); } /* the list: 1000 pointers */
    static msvc6::MsvcString &SingleText() { return ::game::LobbyScreenState::Instance().singleText; } /* "Singleplayer" */
    static msvc6::MsvcString &MultiText() { return ::game::LobbyScreenState::Instance().multiText; } /* "Multiplayer" */
    static msvc6::MsvcString &UserText() { return ::game::LobbyScreenState::Instance().userText; } /* "User" */


    static uint8_t &NetError() { return ::game::LobbyScreenState::Instance().netError; } /* set by the ctor (0); the HandleEvent (original) reads it */
    static int &IsMulti() { return reinterpret_cast<int &>(::game::LobbyScreenState::Instance().mapListMode); } /* the list mode: 0 (SingleText), 1 (MultiText) or 2 (UserText); the ctor sets 1 when the flag is set, the HandleEvent sets 2 too */
    static int &SelectedIndex() { return reinterpret_cast<int &>(::game::LobbyScreenState::Instance().selectedMapIndex); } /* the index given to SelectEntry by ScanMaps (-1 when the list is empty) */
    static msvc6::MsvcString &SelectedText() { return ::game::LobbyScreenState::Instance().selectedText; } /* the player text of the selected map (a copy of the settings +0x2C4) */
    static uint8_t &Flag24() { return ::game::LobbyScreenState::Instance().flag24; } /* 1 when the selected entry's flags 0x30..0x33 sum to more than 1 */
    static uint8_t &Flag25() { return ::game::LobbyScreenState::Instance().flag25; } /* 1 when the selected entry's cycleC is 0 */
    static uint8_t &Flag28() { return ::game::LobbyScreenState::Instance().flag28; } /* 1 when the selected entry's setupCount is not 1 */
    static CMapEntry **&Cursor() { return reinterpret_cast<CMapEntry ** &>(::game::LobbyScreenState::Instance().mapCursor); } /* the list cursor: the start of the list (0x7B778C) */
    static int &Count() { return reinterpret_cast<int &>(::game::LobbyScreenState::Instance().mapCount); } /* the number of entries */
    static uint8_t &FrameInit() { static uint8_t value{}; return value; } /* bit 0: the last render time is set (RunFrame) */
    static DWORD &LastRender() { static DWORD value{}; return value; } /* the last render (timeGetTime) */

    static int &ListScroll() { return GAME_VAR(int, 0x00A15884u); } /* the entry shown in the first row of the list */
    static uint8_t &ListRedrawing() { return GAME_VAR(uint8_t, 0x00A1587Au); } /* 1 while RefreshList fills the rows */
    /* the text of the edit field 0x9BE (at most 8 characters; guess: the password of the game) */
    static msvc6::MsvcString &EditText() { return ::game::LobbyScreenState::Instance().editText; }
    static const int LIST_ROWS = 7;            /* rows of the list, six controls each (the table at 0x5FE328) */

    static const int LIST_SLOTS = 1000;        /* the list at 0x7B778C: 1000 pointers (0xFA0 bytes) */
    explicit CStateLobbyMapSettings(int flag); /* 0x4d1950 (the factory passes the flag; the low byte is kept) */
    ~CStateLobbyMapSettings() override;        /* 0x4d1d90 (deleting: 0x4d1d70) */
    bool Run() override;                       /* 0x4d2620 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4d2690 (ret 4; CStateLobbyMapSettings_Events.cpp) */
    void Open();                               /* 0x4d3190: OpenDialog(3 or 0x12, 0x53DC40) */
    void SortEntries();                        /* 0x4d3720: bubble sort of the map list by 0x4d3780 (void: eax is not a result) */
    int ScanMaps();                            /* 0x4d1df0 (thiscall, no stack arguments, ret 0): fills the list with the maps; returns their count */
    void SelectEntry(int index);               /* 0x4d31c0 (thiscall, one stack argument, ret 4): the selection; -1 clears it */
    void RefreshEntries();                     /* 0x4d3710 (thiscall): SortEntries, then the list refresh 0x53d690 (cdecl, no arguments) */
    /* 0x4d3780 (thiscall, two stack arguments: the list indices; ret 8): the comparator of SortEntries, returns an int */
    int CompareEntries(int first, int second);
    static void RefreshDialog();               /* 0x53d690 (cdecl, no arguments): the game name, list mode, settings texts and RefreshList */
    static void RefreshList();                 /* 0x53cf90 (cdecl, no arguments): the seven rows of the map list and the flag controls */
    static void ClearEntries();                /* 0x4d2530: frees the list and zeroes its count and cursor */
    static void FreeEntry(CMapEntry *e);       /* 0x4d2580: the entry's three strings (the entry itself is freed by the caller) */
    static ::game::states::CGameState *CC_CDECL Create(int flag); /* 0x4d18f0 */

    uint8_t  flag;       /* +0x04: the flag the factory passes (0 or not) */
    uint32_t sortKind;   /* +0x08: the key kind of the map list's sort, 0 (the ctor); the list's key click sets it (kEventSortKey) */
    uint8_t  isSortInverted; /* +0x0C: 1 (the ctor); a click on the same key toggles it, a new key sets it to 1 */
    int      dialogId;   /* +0x10: 3 when the flag is set, 0x12 otherwise (set by Open, read by the dtor) */
};
/* the member offsets (flag +0x04, sortKind +0x08, isSortInverted +0x0C, dialogId +0x10) are not asserted: offsetof is not
 * defined for the class (it has the base's virtual functions), the fields are in the comments above */
static_assert(sizeof(CStateLobbyMapSettings) == 0x14, "CStateLobbyMapSettings is the 0x14-byte object of the factory");
}

/* hook entry points (original addresses in the comments); the thiscall ones take the state in ECX */
::game::states::lobby::CStateLobbyMapSettings *CC_THISCALL S4R_CStateLobbyMapSettings_ctor(::game::states::lobby::CStateLobbyMapSettings *self, int flag); /* 0x4d1950 */
::game::states::lobby::CStateLobbyMapSettings *CC_THISCALL S4R_CStateLobbyMapSettings_DeletingDtor(::game::states::lobby::CStateLobbyMapSettings *self, int flags); /* 0x4d1d70 */
void CC_THISCALL S4R_CStateLobbyMapSettings_dtor(::game::states::lobby::CStateLobbyMapSettings *self);   /* 0x4d1d90 */
bool CC_THISCALL S4R_CStateLobbyMapSettings_Run(::game::states::lobby::CStateLobbyMapSettings *self);    /* 0x4d2620 */
bool CC_THISCALL S4R_CStateLobbyMapSettings_HandleEvent(::game::states::lobby::CStateLobbyMapSettings *self, const engine::CEvn_Event *ev); /* 0x4d2690 (ret 4) */
void CC_THISCALL S4R_CStateLobbyMapSettings_Open(::game::states::lobby::CStateLobbyMapSettings *self);   /* 0x4d3190 */
void CC_THISCALL S4R_CStateLobbyMapSettings_SortEntries(::game::states::lobby::CStateLobbyMapSettings *self); /* 0x4d3720 */
void CC_THISCALL S4R_CStateLobbyMapSettings_ClearEntries(::game::states::lobby::CStateLobbyMapSettings *self); /* 0x4d2530 */
void CC_THISCALL S4R_CStateLobbyMapSettings_FreeEntry(::game::states::lobby::CMapEntry *e);            /* 0x4d2580 */
int CC_THISCALL S4R_CStateLobbyMapSettings_CompareEntries(::game::states::lobby::CStateLobbyMapSettings *self, int first, int second); /* 0x4d3780 (ret 8) */
int CC_THISCALL S4R_CStateLobbyMapSettings_ScanMaps(::game::states::lobby::CStateLobbyMapSettings *self);   /* 0x4d1df0 (ret 0) */
void CC_THISCALL S4R_CStateLobbyMapSettings_SelectEntry(::game::states::lobby::CStateLobbyMapSettings *self, int index); /* 0x4d31c0 (ret 4) */
void CC_THISCALL S4R_CStateLobbyMapSettings_RefreshEntries(::game::states::lobby::CStateLobbyMapSettings *self);        /* 0x4d3710 */
void CC_CDECL S4R_CStateLobbyMapSettings_RefreshDialog();                                                              /* 0x53d690 */
void CC_CDECL S4R_CStateLobbyMapSettings_RefreshList();                                                                /* 0x53cf90 */
bool CC_CDECL S4R_MapSettingsDialogProc(int cmd, int wParam, int lParam);                                              /* 0x53dc40 (GuiDialogProc) */

#endif
