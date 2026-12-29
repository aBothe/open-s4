/* game/states/lobby/CStateLobbyGameSettings.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOBBYGAMESETTINGS_HPP
#define S4R_CSTATELOBBYGAMESETTINGS_HPP

#include "game/CLineList.hpp"
#include "game/LobbyScreenState.hpp"
#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "msvc6_string.h"
#include "game/states/CGameState.hpp"
#include "game/GuiRefresh.hpp"

/* The network game settings screen (STATE_NETGAME, factory 0x4CD040): vtable 0x5D9460 (slot 0 deleting dtor 0x4CD630,
 * slot 1 Run 0x4CE330, slot 2 HandleEvent 0x4CE550, slot 3 0x4CDB60 (ret 4), slot 4 0x4D0EF0 (ret 8)). The ctor 0x4CD0A0
 * (ret 4, SEH prologue) and the body 0x4CD690 (SEH prologue: sets the vtable, closes the dialog at +0x8050, the apply of
 * the settings; not decoded further) are the original code.
 *
 * HandleEvent 0x4CE550 is rebuilt in CStateLobbyGameSettings_Events.cpp.
 * Rebuilt here: the factory 0x4CD040, Run 0x4CE330, the deleting dtor 0x4CD630, the body 0x4CD690 (DtorBody), slot 4 0x4D0EF0 (FillRecord), the redraw
 * step 0x57D300 (RedrawStep), the code step 0x4CE440 (CodeStep), the line helpers 0x4CEEE0 (AddNamedLine) and 0x57D350
 * (ShowNamedLine), and the ctor 0x4CD0A0 (Construct). Slot 3 0x4CDB60 is in CStateLobbyGameSettings_Update.cpp. The fields below are the ones Run, the dtor and
 * FillRecord use. The eight player records at +0x004 are the array that FillRecord and the LoadMP state fill. */
namespace game::states::lobby {
class CStateLobbyGameSettings : public ::game::states::CGameState {
public:

    struct Record;
    /* the static record of the summary panel (0x7B7618), which the constructor passes to FillRecord */
    static Record &SummaryRecord() { return *reinterpret_cast<Record *>(::game::LobbyScreenState::Instance().summaryRecord); }

    static uint8_t &FrameInit() { return ::game::LobbyScreenState::Instance().settingsFrameInit; } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return reinterpret_cast<DWORD &>(::game::LobbyScreenState::Instance().settingsLastRender); }
    static uint8_t &LastCode() { return ::game::LobbyScreenState::Instance().lastCode; }
    static uint8_t &SkipApply() { return ::game::LobbyScreenState::Instance().skipApply; }
    static uint8_t &ApplyOnDtor() { return ::game::LobbyScreenState::Instance().applyOnDestruction; }
    static uint8_t &LobbyReadyFlag() { return ::game::LobbyScreenState::Instance().lobbyReadyFlag; } /* the result of CheckReady (name is a guess) */
    static uint8_t &CodeFlag() { return ::game::LobbyScreenState::Instance().codeFlag; } /* set by CodeStep (its name is not known) */

    static constexpr int GS_DIRTY_COUNT = 8;   /* the flag bytes at +0x8054..+0x805B (Run loops over them) */
    static constexpr int GS_RECORD_COUNT = 8;  /* the player records at +0x004 (one per settings player slot) */

    /* One player record (0x838 bytes). Offsets are from the start of the record. */
    struct Record {
        uint8_t m_flag000;                     /* +0x000: set to 1 for every record by the LoadMP fill (0x4D14C0), the selected one to 0 */
        uint8_t m_pad001[3];
        msvc6::MsvcWString m_name;             /* +0x004: a copy of the settings' name (CGameSettings +0x000) */
        msvc6::MsvcString  m_text14;           /* +0x014: a copy of the string argument of FillRecord */
        msvc6::MsvcString  m_text24;           /* +0x024: set by the LoadMP fill */
        msvc6::MsvcString  m_text34;           /* +0x034: "Conflict Mode" */
        Record            *m_list;             /* +0x044: the first record of the array (the GameSettings object + 4) */
        int32_t            m_048;              /* +0x048: set to 1 by the LoadMP fill */
        int32_t            m_04c;              /* +0x04C: CGameSettings m_sessionPlayerCount (slot 3) */
        int32_t            m_050;              /* +0x050: a copy of CGameSettings +0x058 */
        int32_t            m_054;              /* +0x054: CGameSettings m_mapSize (slot 3) */
        uint8_t            m_058;              /* +0x058: set to 1 by the LoadMP fill */
        uint8_t            m_059;              /* +0x059: CGameSettings +0x317 == 0 */
        uint8_t            m_05a;              /* +0x05A: the flag at +0x41C4 of the GameSettings object */
        uint8_t            m_05b;              /* +0x05B: CGameSettings +0x2AC == 0 */
        uint8_t            m_05c;              /* +0x05C: CGameSettings +0x4A7 */
        uint8_t            m_05d;              /* +0x05D: CGameSettings addOnFlags */
        uint8_t            m_pad05E[2];
        int32_t            m_logos[8];         /* +0x060: CGameSettings m_158 */
        int32_t            m_ownLogo;          /* +0x080: the local player's m_158 */
        int32_t            m_084;              /* +0x084: the local player's m_slot */
        int32_t            m_088;              /* +0x088: the local player's m_race */
        int32_t            m_08c;              /* +0x08C: the local player's m_team */
        int32_t            m_090;              /* +0x090: the local player's m_158 */
        uint8_t            m_094;              /* +0x094: the result of CheckReady */
        uint8_t            m_095;              /* +0x095: CGameSettings isLadderGame */
        uint8_t            m_pad096[0xA8 - 0x96];
        uint8_t            m_0a8;              /* +0x0A8: set to 0 by FillRecord and the LoadMP fill */
        uint8_t            m_0a9;              /* +0x0A9: set to 1 by FillRecord */
        uint8_t            m_0aa;              /* +0x0AA: the local player's m_1ac is 6 */
        uint8_t            m_0ab;              /* +0x0AB: CGameSettings +0x294 */
        uint8_t            m_pad0AC[0x838 - 0xAC];

        /* 0x4cd650 (thiscall, no argument; ret 0): the original record destructor (EhVectorDestructorIterator calls it for each
         * record). It releases the string whose object is at record +8 and clears its three words; see the .cpp. */
        void Destroy();
    };

    static ::game::states::CGameState *CC_CDECL Create(int flag); /* 0x4cd040 */

    /* 0x4cd0a0 (thiscall, one stack argument: the flag; ret 4): the constructor (CStateLobbyGameSettings.cpp).
       The eight records and the 1000 strings are built under two unwind guards; the rest is ConstructTail. */
    explicit CStateLobbyGameSettings(int flag);
    ~CStateLobbyGameSettings() override; /* the body DtorBody (0x4cd690) */
    CStateLobbyGameSettings *AsLobbyGameSettings() override { return this; }
    void ConstructTail(int flag);
    bool Run() override;                     /* 0x4ce330 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4ce550 (CStateLobbyGameSettings_Events.cpp) */
    /* 0x4cdb60 (slot 3; thiscall, one stack argument; ret 4): copies the settings into the slots and the summary record; with
       refreshGui the GUI and the cursor are updated too (CStateLobbyGameSettings_Update.cpp) */
    void Update(bool refreshGui);

    /* 0x4cd690 (thiscall, no stack argument; ret 0): the body of the deleting dtor (the SEH frame is not reproduced). Stores the
     * vtable, applies a pending change (0x4CEF90) under two flags, closes the dialog at +0x8050, clears the strings (0x4CDA80),
     * destroys the 1000 strings at +0x41D0 and the eight records, then stores the CGameState vtable. */
    void DtorBody();

    /* 0x4cda80 (thiscall, no argument; ret 0): clears the 1000 strings at +0x41D0 to the constant text at 0x6829C4 (the loop
     * of the listing; the buffer is reused or released as the listing decides), then stores 0 at +0x41C8. (CStateLobbyGameSettings.cpp) */
    void ClearTexts();

    /* 0x4cd740 (thiscall, no argument; ret 0; returns al): fills m_texts with the "Logo\*.PNG" files the probe accepts (up to
       1000), then returns whether at least eight were found (CStateLobbyGameSettings_Logos.cpp) */
    bool CollectLogoFiles();

    /* 0x57d300 (cdecl, no arguments; ret 0): the redraw step. When the current state is a settings screen (RTTI cast by
     * __RTDynamicCast, 0x5B03B0), its vtable slot 3 runs with 1. Then, when the CGameHost (0xA31BF8) is the host,
     * the event 0x403 with 0 goes to its sendTarget (0x59BB90, not rebuilt). */
    static void CC_CDECL RedrawStep();

    /* 0x5394c0 (cdecl, no arguments; ret 0): the redraw of the settings dialog: visibility, enable flags, images, texts and
       tooltips of the controls from CGameSettings, the player records and the summary record (CStateLobbyGameSettings_RedrawDialog.cpp) */
    static void CC_CDECL RedrawDialog();

    /* 0x4ceee0 (thiscall, two stack arguments: the name and the text; ret 8; the object in ecx is not used, so this is static):
     * the line "name: text" is added to the lobby's list (CLineList::AddLineShowLast). The name is cut after twelve
     * characters and then ends with a '.'. The name of this function is a guess from its job. */
    static void AddNamedLine(const wchar_t *name, const wchar_t *text);

    /* 0x57d350 (cdecl, two stack arguments: the name and the text; ret 0): the current state is cast to this class (the same
     * __RTDynamicCast as RedrawStep); when that is not null, its vtable slot 3 runs with 1. Then AddNamedLine runs. */
    static void CC_CDECL ShowNamedLine(const wchar_t *name, const wchar_t *text);

    /* 0x4ce440 (cdecl, no arguments; ret 0): the code step of Run. In a network game (+0x290 == 2) with +0x294 set, the flag at
     * 0x7B76C4 becomes 1. Otherwise it is set to whether the record picked by CGameSettings::FindLocalPlayerIndex (0x4F1530) has a m_text24 length
     * other than 6. The records are the array at this + 4 (0x7B765C). */
    static void CC_CDECL CodeStep();

    /* 0x4d0ef0 (thiscall, two stack arguments: the record and a string; ret 8). Fills the record from the settings and the
     * string, then calls vtable slot 3 of this object with 0; the result of that call is returned. */
    int FillRecord(Record *rec, const msvc6::MsvcString *name);

    /* 0x4cf910 (cdecl, no arguments; ret 0; returns eax): compiles the logo graphics with RTComp.dll; 0, -6 or -7
       (CStateLobbyGameSettings_RtCompiler.cpp) */
    static int32_t CheckRtCompiler();

    /* 0x4cf370 (ecx not read, so static; ret 0; returns al): false when a slot with its m_1a0 byte set has a player type, when
       (with SkipApply set, 0x7B7673) a record of a slot without that byte does not have a second text of six characters, or when
       isLadderGame is set and fewer players of type 1 than m_sessionPlayerCount exist (CStateLobbyGameSettings_Ready.cpp) */
    static bool CheckReady();

    /* 0x00661518: the selected slot of the settings screen */
    static inline int32_t s_selectedSlot = -1; /* 0x00661518 */
    static int32_t &SelectedSlot() { return s_selectedSlot; }
    /* 0x00A15860: the click gate of the slot buttons */
    static uint8_t &ClickGate() { static uint8_t value; return value; }
    /* 0x007B7672: the skip flag of the settings screen */
    static uint8_t &SkipFlag7672() { return ::game::LobbyScreenState::Instance().skipFlag7672; }
    /* 0x007B7674: when zero, the constructor resets the cursor shape after it opened the dialog (the name is a guess) */
    static uint8_t &CursorFlag7674() { return ::game::LobbyScreenState::Instance().cursorFlag7674; }
    /* 0x00A1585A: the open-in-progress flag, set while the open message runs (OpenBusy; the name is a guess) */
    static uint8_t &OpenBusy() { static uint8_t value; return value; }
    /* 0x00A15854: the line count of the list at 0xA0BB90 (LineTopLimit; the name is a guess) */
    static int32_t &LineTopLimit() { return ::game::CLineList::Shared().top; }
    /* 0x007B7698: the user's logo image of the settings screen (UserLogoImage) */
    static int32_t &UserLogoImage() { return ::game::LobbyScreenState::Instance().userLogoImage; }
    /* 0x007B76C2: the select flag of the control 0x8C4, the local player's toggle (SelectFlag76C2) */
    static uint8_t &SelectFlag76C2() { return ::game::LobbyScreenState::Instance().selectFlag76C2; }
    /* 0x007B765C: the record table of the settings screen (a pointer stored at the address) */
    static Record *&Records() { return reinterpret_cast<Record * &>(::game::LobbyScreenState::Instance().playerRecords); }
    /* 0x00A31B00: the lower limit of a player's value (m_258) that gives the slot state 0 (the names are guesses: the value
       limits of Update, state 1 below PlayerValueLimitHigh, state 2 from there) */
    static uint32_t &PlayerValueLimitLow() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_PingGood)); }
    /* 0x00A31BF0: the upper limit of the same value; below it the slot state is 1, from it on 2 */
    static uint32_t &PlayerValueLimitHigh() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_PingAverage)); }
    /* one record of the slot table at 0x5FDD30 (eight records of 0x2C bytes): the slot number label of the slot, and the pair of slot controls at +0x24 */
    struct SlotRecord {
        int32_t label;        /* +0x00: the control of the slot number */
        int32_t unused04[8];  /* +0x04 */
        int32_t pairFirst;    /* +0x24: disabled first (when the byte 0x7B7672 is 0) */
        int32_t pairSecond;   /* +0x28 */
    };
    static_assert(sizeof(SlotRecord) == 0x2C, "SlotRecord is 0x2C bytes");
    /* 0x5FDD30 to 0x5FDF48, one block: the slot table (eight rows of eleven words), then the image tables by team (word 88),
       start slot (96), race (105), state28 (111), choice (115) and the rows of three words by player type (122) */
    static constexpr int32_t kSlotDialogWords[134] = {
        2155, 2163, 2265, 2171, 2190, 2257, 2198, 2206, 2214, 2222, 2230,
        2156, 2164, 2266, 2172, 2191, 2258, 2199, 2207, 2215, 2223, 2231,
        2157, 2165, 2267, 2173, 2192, 2259, 2200, 2208, 2216, 2224, 2232,
        2158, 2166, 2268, 2174, 2193, 2260, 2201, 2209, 2217, 2225, 2233,
        2159, 2167, 2269, 2175, 2194, 2261, 2202, 2210, 2218, 2226, 2234,
        2160, 2168, 2270, 2176, 2195, 2262, 2203, 2211, 2219, 2227, 2235,
        2161, 2169, 2271, 2177, 2196, 2263, 2204, 2212, 2220, 2228, 2236,
        2162, 2170, 2272, 2178, 2197, 2264, 2205, 2213, 2221, 2229, 2237,
        115, 116, 117, 118, 119, 120, 121, 122, 1, 3, 5,
        7, 9, 11, 13, 15, 17, 33, 34, 32, 35, 38,
        332, 29, 31, 30, 96, 28, 123, 124, 125, 126, 127,
        27, 89, 90, 2274, 87, 88, 2278, 93, 94, 2265, 97,
        98, 2316,
    };
    static const SlotRecord *SlotTable() { return reinterpret_cast<const SlotRecord *>(kSlotDialogWords); }
    /* 0x53a2c0 (cdecl, no arguments; ret 0): the init of the open: the gate on, the slot -1, the texts, the slot pairs, the labels, the line list; CStateLobbyGameSettings_OpenInit.cpp */
    static void CC_CDECL OpenDialogInit();

    /* 0x4cf330 (thiscall, no arguments; ret 0): opens the settings dialog (4 or 0x13, see SkipApply); CStateLobbyGameSettings_OpenDialog.cpp */
    void OpenDialog();

    /* 0x4cf540 (thiscall, no arguments; ret 0): the preview of the settings' map file: the map object (0x65D6D0) loads it, and
       the preview image is drawn into the dialog's control 0x8C6 (CStateLobbyGameSettings_Ready.cpp) */
    void DrawMapPreview();

    /* 0x4cef90 (thiscall, two stack arguments a and b; ret 8): the apply of one change (see the cpp) */
    void ApplyChange(int a, int b);

    Record  m_records[GS_RECORD_COUNT];      /* +0x004..+0x41C3 */
    uint8_t m_41c4;                          /* +0x41C4: copied into record +0x05A by FillRecord */
    uint8_t m_bulk2[0x41C8 - 0x41C5];        /* +0x41C5..+0x41C7: not named */
    int32_t m_41c8;                          /* +0x41C8: set to 0 as the last store of ClearTexts (0x4CDA80) */
    int32_t m_localPlayerIndex;              /* +0x41CC: the settings' local player index (CGameSettings +0x4A5, sign-extended), set by ConstructTail; its readers are not known */
    msvc6::MsvcString m_texts[0x3E8];        /* +0x41D0..+0x804F: 1000 strings, destroyed by DtorBody (their use is not known) */
    int     m_dialog;                        /* +0x8050: the dialog the body closes (CloseDialog in 0x4CD690) */
    uint8_t m_dirty[GS_DIRTY_COUNT];         /* +0x8054: one flag per changed setting, cleared by Run */
};
static_assert(sizeof(::game::states::CGameState) == 4, "CGameState is the vtable pointer only");
static_assert(sizeof(CStateLobbyGameSettings::Record) == 0x838, "a player record is 0x838 bytes (stride of the array)");
static_assert(__builtin_offsetof(CStateLobbyGameSettings::Record, m_name) == 0x004, "Record::m_name");
static_assert(__builtin_offsetof(CStateLobbyGameSettings::Record, m_text14) == 0x014, "Record::m_text14");
static_assert(__builtin_offsetof(CStateLobbyGameSettings::Record, m_text24) == 0x024, "Record::m_text24");
static_assert(__builtin_offsetof(CStateLobbyGameSettings::Record, m_text34) == 0x034, "Record::m_text34");
static_assert(__builtin_offsetof(CStateLobbyGameSettings::Record, m_list) == 0x044, "Record::m_list");
static_assert(__builtin_offsetof(CStateLobbyGameSettings::Record, m_050) == 0x050, "Record::m_050");
static_assert(__builtin_offsetof(CStateLobbyGameSettings::Record, m_058) == 0x058, "Record::m_058");
static_assert(__builtin_offsetof(CStateLobbyGameSettings::Record, m_05c) == 0x05C, "Record::m_05c");
static_assert(__builtin_offsetof(CStateLobbyGameSettings::Record, m_0a8) == 0x0A8, "Record::m_0a8");
static_assert(__builtin_offsetof(CStateLobbyGameSettings::Record, m_0ab) == 0x0AB, "Record::m_0ab");
static_assert(sizeof(CStateLobbyGameSettings) == 0x805C, "CStateLobbyGameSettings is 0x805C bytes (factory 0x4CD040)");
/* offsets without offsetof (the class is polymorphic): the base, then the blocks in order */
static_assert(sizeof(::game::states::CGameState) + sizeof(CStateLobbyGameSettings::m_records) + sizeof(CStateLobbyGameSettings::m_41c4)
              + sizeof(CStateLobbyGameSettings::m_bulk2) + sizeof(CStateLobbyGameSettings::m_41c8) + sizeof(CStateLobbyGameSettings::m_localPlayerIndex)
              + sizeof(CStateLobbyGameSettings::m_texts) == 0x8050, "m_dialog at 0x8050");static_assert(0x8050 + sizeof(CStateLobbyGameSettings::m_dialog) == 0x8054, "m_dirty at 0x8054");
}

/* hook entry points (original addresses in the comments); the thiscall ones take the state in ECX */
bool CC_THISCALL S4R_CStateLobbyGameSettings_Run(::game::states::lobby::CStateLobbyGameSettings *self); /* 0x4ce330 */
void CC_CDECL S4R_CStateLobbyGameSettings_RedrawStep(); /* 0x57d300 */
void CC_CDECL S4R_CStateLobbyGameSettings_RedrawDialog(); /* 0x5394c0 */
void CC_THISCALL S4R_CStateLobbyGameSettings_Update(::game::states::lobby::CStateLobbyGameSettings *self, bool refreshGui); /* 0x4cdb60 (ret 4) */
bool CC_THISCALL S4R_CStateLobbyGameSettings_HandleEvent(::game::states::lobby::CStateLobbyGameSettings *self, const engine::CEvn_Event *ev); /* 0x4ce550 (ret 4) */
void CC_CDECL S4R_CStateLobbyGameSettings_CodeStep(); /* 0x4ce440 */
bool CC_CDECL S4R_CStateLobbyGameSettings_CheckReady(); /* 0x4cf370 */
void CC_THISCALL S4R_CStateLobbyGameSettings_DrawMapPreview(::game::states::lobby::CStateLobbyGameSettings *self); /* 0x4cf540 */
void CC_THISCALL S4R_CStateLobbyGameSettings_DtorBody(::game::states::lobby::CStateLobbyGameSettings *self); /* 0x4cd690 */
::game::states::lobby::CStateLobbyGameSettings *CC_THISCALL S4R_CStateLobbyGameSettings_DeletingDtor(::game::states::lobby::CStateLobbyGameSettings *self, int flags); /* 0x4cd630 */
int CC_THISCALL S4R_CStateLobbyGameSettings_FillRecord(::game::states::lobby::CStateLobbyGameSettings *self, ::game::states::lobby::CStateLobbyGameSettings::Record *rec, const msvc6::MsvcString *name); /* 0x4d0ef0 */
void CC_THISCALL S4R_CStateLobbyGameSettings_ClearTexts(::game::states::lobby::CStateLobbyGameSettings *self); /* 0x4cda80 */
bool CC_THISCALL S4R_CStateLobbyGameSettings_CollectLogoFiles(::game::states::lobby::CStateLobbyGameSettings *self); /* 0x4cd740 (ret 0; returns al) */
void CC_THISCALL S4R_CStateLobbyGameSettings_RecordDestroy(::game::states::lobby::CStateLobbyGameSettings::Record *rec); /* 0x4cd650 */
int32_t CC_CDECL S4R_CStateLobbyGameSettings_CheckRtCompiler(); /* 0x4cf910 */
void CC_THISCALL S4R_CStateLobbyGameSettings_ApplyChange(::game::states::lobby::CStateLobbyGameSettings *self, int a, int b); /* 0x4cef90 */
void CC_THISCALL S4R_CStateLobbyGameSettings_AddNamedLine(::game::states::lobby::CStateLobbyGameSettings *self, const wchar_t *name, const wchar_t *text); /* 0x4ceee0 */
void CC_CDECL S4R_CStateLobbyGameSettings_ShowNamedLine(const wchar_t *name, const wchar_t *text); /* 0x57d350 */
void CC_THISCALL S4R_CStateLobbyGameSettings_OpenDialog(::game::states::lobby::CStateLobbyGameSettings *self); /* 0x4cf330 (ret 0) */
::game::states::lobby::CStateLobbyGameSettings *CC_THISCALL S4R_CStateLobbyGameSettings_Construct(::game::states::lobby::CStateLobbyGameSettings *self, int flag); /* 0x4cd0a0 (ret 4; returns this) */

#endif
