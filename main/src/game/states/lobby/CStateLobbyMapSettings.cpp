/**
 * @file CStateLobbyMapSettings.cpp
 * @brief CStateLobbyMapSettings (0x14 bytes; its list entries are CMapEntry, 0x58 bytes each)
 * @details
 *   `src/game/states/lobby/CStateLobbyMapSettings.cpp` (+ `.hpp`)
 *   factory 0x4D18F0, ctor 0x4D1950, deleting dtor 0x4D1D70, dtor 0x4D1D90, Run 0x4D2620, Open 0x4D3190, list clear 0x4D2530, list entry dtor 0x4D2580
 *   The Map Settings screen (reached by Create on the Connect screen): the map list, the game settings controls and the wide game name ("%s's Game" when the name text is "dummy"). The map scanner ScanMaps 0x4D1DF0 (called by the ctor), SelectEntry 0x4D31C0 and RefreshEntries 0x4D3710 are rebuilt from the listings; HandleEvent 0x4D2690 is in CStateLobbyMapSettings_Events.cpp.
 *   Run in the game: the screen (Multiplayer, icon c, Create) was byte-identical to the original before the scanner port; the scanner, SelectEntry, the unwind frames (the original's SEH cleanup is not reproduced) and HandleEvent were not built or run.
 */

/*
 * CStateLobbyMapSettings.cpp - CStateLobbyMapSettings, the map settings of a multiplayer game. Rebuilt: the factory
 * 0x4D18F0, the ctor 0x4D1950, the deleting dtor 0x4D1D70, the dtor 0x4D1D90, Run 0x4D2620, Open 0x4D3190, the list
 * clear 0x4D2530, the list entry dtor 0x4D2580 and the sort comparator 0x4D3780 (CompareEntries; original addresses).
 * Also rebuilt: the map scanner ScanMaps 0x4D1DF0 (called by the ctor at its end; fills the list), the selection
 * SelectEntry 0x4D31C0 and the list refresh RefreshEntries 0x4D3710 (written from the listings; not yet built or run).
 * HandleEvent 0x4D2690 is rebuilt in CStateLobbyMapSettings_Events.cpp (the vtable slot 2).
 * Also rebuilt: the dialog refresh RefreshDialog 0x53D690 and the list rows RefreshList 0x53CF90.
 * Original code called by address (boundary): the net object's deleting dtor (vtable slot 0),
 * the dialog procedure 0x53DC40, the player name copy 0x4BDAE0, the dtor of CGameSettings 0x4EDF10 (through the
 * rebuilt CGameSettings class), and the MSVCRT and MSVCP60 imports through the game's IAT.
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD2.hpp"
#include "game/savegame/MsvcFindData.hpp"
#include "resources/CTextManager.hpp"
#include "game/CGameSettings.hpp"
#include "config/CConfigManager.hpp"
#include "game/states/lobby/LobbyCommon.hpp"
#include "game/states/lobby/CStateLobbyMapSettings.hpp"
#include "game/states/lobby/CMapEntry.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/GuiRefresh.hpp"
#include "Win32Imports.h"
#include "msvc6_crt.h"
#include "game/GuiRefreshRandomMapParameters.hpp"
#include "game/net/CNetGame.hpp"
#include "engine/GuiDialog.hpp"
#include "util/BoundedText.hpp"

using ::game::states::CGameState;
using ::game::states::lobby::CMapEntry;
using ::game::states::lobby::CStateLobbyMapSettings;

#define MS_DIALOG_SINGLE    engine::GuiDialog::Dialog12   /* dialog id when the flag is 0 */
#define MS_DIALOG_MULTI     engine::GuiDialog::Dialog03/* dialog id when the flag is set */
#define MS_TEXT_ID          0x315       /* the text of the default game name: "dummy" or the "%s's Game" format */
#define MS_TEXT_DUMMY       L"dummy"    /* the text is replaced by the format L"%s's Game" when it is "dummy" */
#define MS_TEXT_FORMAT      L"%s's Game"
#define MS_SETTINGS_SIZE    0x4C4       /* CGameSettings object size */
#define MS_LIST_SLOTS       1000        /* the list at 0x7B778C: 1000 pointers */


namespace game::states::lobby {

/* a narrow buffer is released as the original's inline code does it: the reference byte before the buffer is 0 or
 * 0xFF (the block is freed from ptr - 1), otherwise the byte is decremented (the same code as CStateLobbyConnect) */
static void ReleaseNarrow(char *ptr)
{
    if (ptr == nullptr)
        return;
    unsigned char *rc = (unsigned char *)ptr - 1;
    if (*rc == 0 || *rc == 0xFF)
        util::Free(ptr - 1);
    else
        *rc = (unsigned char)(*rc - 1);
}

/* a string of the settings: a temporary string with the flag as its allocator byte gets the text, and the global is
 * assigned from it (the original's three copies: "Singleplayer", "Multiplayer", "User") */
static void AssignNamedText(msvc6::MsvcString &dst, const char *text, uint8_t flag)
{
    msvc6::MsvcString tmp;
    tmp.InitEmpty();
    tmp.allocator = (char)flag;
    tmp.Assign(text);
    dst.Assign(tmp);
    tmp.Free();
}

/* 0x4D18F0: the factory (the state is 0x14 bytes; the flag is passed on) */
CGameState *CC_CDECL CStateLobbyMapSettings::Create(int flag)
{
    void *mem = util::Alloc<CStateLobbyMapSettings>();
    if (mem == nullptr)
        return nullptr;
    return new (mem) CStateLobbyMapSettings(flag);
}

/* 0x4D1950: the vtable, the flag and the state's fields are set; the network object of an earlier screen is dropped;
 * the game settings are replaced by new ones; the list is zeroed; the three texts are set ("Singleplayer",
 * "Multiplayer", "User"); the dialog is opened; the wide game name is made from the text 0x315 (a format with the
 * player's name); the map scanner fills the list. */
CStateLobbyMapSettings::CStateLobbyMapSettings(int flagArg)
{
    CStateLobbyMapSettings::NetError() = 0;
    flag = (uint8_t)flagArg;
    sortKind = 0;
    isSortInverted = 1;
    ::GuiRefreshRandomMapParameters::Byte76EC() = flag;

    if (::game::net::CNetGame::Current() != nullptr) {
        ::game::net::CNetGame::Current()->DeletingDestructor(1);
        ::game::net::CNetGame::Current() = nullptr;
    }

    game::CGameSettings *old = ::game::CGameSettings::Current();
    if (old != nullptr) {
        old->~CGameSettings();
        util::Free(old);
        ::game::CGameSettings::Current() = nullptr;
    }
    void *settingsMem = game_new(MS_SETTINGS_SIZE);
    ::game::CGameSettings::Current() = (settingsMem != nullptr) ? new (settingsMem) game::CGameSettings() : nullptr;

    for (int i = 0; i < MS_LIST_SLOTS; i++)
        CStateLobbyMapSettings::Entries()[i] = nullptr;

    AssignNamedText(CStateLobbyMapSettings::SingleText(), "Singleplayer", flag);
    AssignNamedText(CStateLobbyMapSettings::MultiText(), "Multiplayer", flag);
    AssignNamedText(CStateLobbyMapSettings::UserText(), "User", flag);

    ::game::states::addons::CStateMDRandomMapParameters::Unnamed7710() = 0;
    CStateLobbyMapSettings::IsMulti() = (flag != 0) ? 1 : 0;
    Open();
    CStateLobbyMapSettings::Cursor() = CStateLobbyMapSettings::Entries();

    /* the wide name: the text 0x315 is converted; "dummy" is replaced by the format "%s's Game"; the format is
     * filled with the player's name and the result is the wide name */
    wchar_t text[0x200];
    crt_mbstowcs(text, resources::CTextManager::Current()->GetText(MS_TEXT_ID), 0x200);
    if (crt_wcscmp(text, MS_TEXT_DUMMY) == 0)
        util::CopyText(text, MS_TEXT_FORMAT);

    msvc6::MsvcWString player; /* a copy of the player's name (the original does not free this copy) */
    ::config::CConfigManager::CopyPlayerName(&player);
    wchar_t out[0x200];
    util::FormatText(out, text, player.CStr());
    /* the wide game name: the format with the player's name */
    ::game::states::addons::CStateMDRandomMapParameters::GameName().Assign(out, (unsigned)crt_wcslen(out));

    ScanMaps();
}

/* 0x4D1D90: the vtable is set, the dialog is closed, the list is freed, the base vtable is set */
CStateLobbyMapSettings::~CStateLobbyMapSettings()
{
    engine::IGuiEngine::Current()->CloseDialog(dialogId);
    ClearEntries();
}

/* 0x4D2580: the entry's strings are released in the order C (+0x48), B (+0x10), A (+0x00); each pointer and its len
 * and res are zeroed. The entry itself is freed by ClearEntries. */
void CStateLobbyMapSettings::FreeEntry(CMapEntry *e)
{
    ReleaseNarrow(e->strC.ptr);
    e->strC.ptr = nullptr;
    e->strC.len = 0;
    e->strC.res = 0;
    ReleaseNarrow(e->strB.ptr);
    e->strB.ptr = nullptr;
    e->strB.len = 0;
    e->strB.res = 0;
    ReleaseNarrow(e->strA.ptr);
    e->strA.ptr = nullptr;
    e->strA.len = 0;
    e->strA.res = 0;
}

/* 0x4D2530: every entry of the list is freed (its strings, then the entry itself) and its slot zeroed; then the cursor
 * and the count are zeroed */
void CStateLobbyMapSettings::ClearEntries()
{
    for (int i = 0; i < MS_LIST_SLOTS; i++) {
        CMapEntry *e = CStateLobbyMapSettings::Entries()[i];
        if (e != nullptr) {
            FreeEntry(e);
            util::Free(e);
            CStateLobbyMapSettings::Entries()[i] = nullptr;
        }
    }
    CStateLobbyMapSettings::Cursor() = nullptr;
    CStateLobbyMapSettings::Count() = 0;
}

/* 0x4D3190: the dialog id is 3 when the flag is set, 0x12 otherwise (kept in the object and in g_currentDialog); the
 * dialog is opened with the original's procedure */
void CStateLobbyMapSettings::Open()
{
    dialogId = (flag != 0) ? MS_DIALOG_MULTI : MS_DIALOG_SINGLE;
    ::game::states::menus::CStateMainMenu::CurrentDialog() = dialogId;
    engine::IGuiEngine::Current()->OpenDialog(dialogId, S4R_MapSettingsDialogProc);
}

/* 0x4D2620: a frame at most every 30 ms (the shared lobby frame) */
bool CStateLobbyMapSettings::Run()
{
    return RunFrame(CStateLobbyMapSettings::FrameInit(), CStateLobbyMapSettings::LastRender());
}

/* 0x4D3720 (thiscall; ret 0): a bubble sort of the map list. CStateLobbyMapSettings::Count() - 1 passes; in each pass every neighbour pair
 * (i, i+1) is compared by 0x4D3780 (this, i, i+1) and swapped when the int result is below 0. eax is not a result
 * (its value at the ret is left over from the loops), so the port is void. */
void CStateLobbyMapSettings::SortEntries()
{
    for (int pass = 0; pass < CStateLobbyMapSettings::Count() - 1; ++pass)
    {
        for (int i = 0; i < CStateLobbyMapSettings::Count() - 1; ++i)
        {
            int r = CompareEntries(i, i + 1);
            if (r < 0)
            {
                CMapEntry *tmp = CStateLobbyMapSettings::Entries()[i];
                CStateLobbyMapSettings::Entries()[i] = CStateLobbyMapSettings::Entries()[i + 1];
                CStateLobbyMapSettings::Entries()[i + 1] = tmp;
            }
        }
    }
}

/* the result of one key: the value v, inverted (bitwise not) when isSortInverted is not 0 (the original's xor with the sbb of the flag) */
static int InvertWhen(int v, uint8_t invert)
{
    return invert != 0 ? ~v : v;
}

/* 0x4D3780 (thiscall, two stack arguments: the indices first and second of the list; ret 8; returns an int, the sign orders the
 * pair). Six rounds, starting at the key kind sortKind: a kind above 4 is skipped, kinds 0 to 4 are compared in turn and then the
 * kind goes on as 0, 1, 2, ... (it wraps from 5 to 0 after the increment). The first key that differs gives the result; when all
 * six rounds are equal the result is 0. The kinds:
 *   0: crt_stricmp of the two strA strings (CStr gives the empty string for a null buffer); the raw result is returned
 *   1: the signed key24: (first <= second) ? -1 : 1
 *   2: the signed key20: the same
 *   3: the unsigned flag30 byte: (first < second) ? 1 : -1
 *   4: the unsigned flag33 byte when the global flag ::GuiRefreshRandomMapParameters::Byte76EC() is not 0, else flag31; the same as 3
 * Each result is inverted when isSortInverted is not 0. */
int CStateLobbyMapSettings::CompareEntries(int first, int second)
{
    const CMapEntry *a = CStateLobbyMapSettings::Entries()[first];
    const CMapEntry *b = CStateLobbyMapSettings::Entries()[second];
    const uint8_t invert = isSortInverted;
    uint32_t kind = sortKind;
    for (int round = 0; round < 6; ++round) {
        switch (kind) {
        case 0: {
            const int r = crt_stricmp(a->strA.CStr(), b->strA.CStr());
            if (r != 0)
                return InvertWhen(r, invert);
            break;
        }
        case 1:
            if (a->key24 != b->key24)
                return InvertWhen(static_cast<int32_t>(a->key24) <= static_cast<int32_t>(b->key24) ? -1 : 1, invert);
            break;
        case 2:
            if (a->key20 != b->key20)
                return InvertWhen(static_cast<int32_t>(a->key20) <= static_cast<int32_t>(b->key20) ? -1 : 1, invert);
            break;
        case 3:
            if (a->flag30 != b->flag30)
                return InvertWhen(a->flag30 < b->flag30 ? 1 : -1, invert);
            break;
        case 4: {
            const bool useFlag33 = ::GuiRefreshRandomMapParameters::Byte76EC() != 0;
            const uint8_t av = useFlag33 ? a->flag33 : a->flag31;
            const uint8_t bv = useFlag33 ? b->flag33 : b->flag31;
            if (av != bv)
                return InvertWhen(av < bv ? 1 : -1, invert);
            break;
        }
        default:
            break; /* kinds above 4 compare nothing */
        }
        /* inc kind; the kind wraps to 0 when it reaches 6 */
        kind += 1;
        if (kind == 6)
            kind = 0;
    }
    return 0;
}

static size_t TextLength(const char *text)
{
    size_t n = 0;
    while (text[n] != 0)
        ++n;
    return n;
}

/* appends text to a zero-terminated buffer of cap bytes (the scanner's path strings stay far below the buffer size) */
static void AppendText(char *dst, size_t cap, const char *text)
{
    size_t len = TextLength(dst);
    for (size_t i = 0; text[i] != 0 && len + 1 < cap; ++i)
        dst[len++] = text[i];
    dst[len] = 0;
}

/* the add-on checks of a map: a map that needs an add-on is kept only when the add-on is present (the flags +0x4AE, +0x4AF,
 * +0x4B0, +0x4B1 of the settings; the two add-on objects are CAddOn 0x7B8B50 and CMissionCD2 0x7B8B54). Returns false when
 * the map is rejected (the original's branches to the discard). */
static bool AddOnsPresent(const ::game::CGameSettings *s)
{
    if (s->m_4ae != 0) {
        if (s->m_4af != 0 && !::addons::CAddOn::CallIsAvailable())
            return false;
        if (!::addons::CAddOn::CallIsAvailable() && !::addons::CMissionCD2::CallIsAvailable())
            return false;
    }
    if ((s->m_4b1 != 0 || s->m_4b0 != 0) && !::addons::CMissionCD2::CallIsAvailable())
        return false;
    return true;
}

/* 0x4D1DF0 (thiscall, no stack arguments, ret 0): the map scanner. Clears the list, then finds the maps in
 * "Map\<Singleplayer or Multiplayer>\*.MAP": each file is loaded as the game settings (LoadMap); a map is kept when it
 * loads, is not a campaign or editor map, has its add-ons and passes the list filter of the mode (::GuiRefreshRandomMapParameters::Byte76EC() selects the flag
 * 0x308 or 0x309). A kept map gets its entry in the list at the count. The selection is 0 (the first map), or -1 when there
 * is none. Returns the count. The original leaves the entry of a filtered-out map in its slot (not counted), and the next
 * file replaces the slot's pointer, so that object is not freed (kept; see BUGS.md). */
int CStateLobbyMapSettings::ScanMaps()
{
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
    engine::IGuiEngine::Current()->EnableEventInput(false);
    ClearEntries();

    /* the list's text by the mode (IsMulti 0, 1 or 2 selects the table entry: SingleText, MultiText or UserText) */
    const msvc6::MsvcString *listTextPtr = &SingleText();
    switch (IsMulti()) {
    case 1:
        listTextPtr = &MultiText();
        break;
    case 2:
        listTextPtr = &UserText();
        break;
    default:
        break;
    }
    const msvc6::MsvcString &listText = *listTextPtr;
    char dir[0x200];
    dir[0] = 0;
    AppendText(dir, sizeof dir, "Map\\");
    AppendText(dir, sizeof dir, listText.CStr());
    AppendText(dir, sizeof dir, "\\");
    char pattern[0x200];
    pattern[0] = 0;
    AppendText(pattern, sizeof pattern, dir);
    AppendText(pattern, sizeof pattern, "*.MAP");

    msvc6::MsvcFindData fd;
    intptr_t handle = crt_findfirst(pattern, &fd);
    int count = 0;
    if (handle != -1) {
        do {
            void *mem = util::Alloc<CMapEntry>();
            CMapEntry *e = static_cast<CMapEntry *>(mem);
            CStateLobbyMapSettings::Entries()[count] = e;
            if (e != nullptr) {
                e->strA.InitEmpty();
                e->strB.InitEmpty();
                e->strC.InitEmpty();
            }

            /* the path of the file: the directory plus the file's name */
            char path[0x200];
            path[0] = 0;
            AppendText(path, sizeof path, dir);
            AppendText(path, sizeof path, fd.name);

            /* LoadMap is called for every file, as the original does (the entry may be null); the human flag is set when
             * the scanner's flag is 0; the host address is 127.0.0.1 */
            msvc6::MsvcString name;
            name.InitEmpty();
            name.Assign(path);
            const bool human = (flag == 0);
            ::game::CGameSettings *s = ::game::CGameSettings::Current();
            const bool loaded = s->LoadMap(name, human ? 1 : 0, 0x0100007F, 0, 0, 0, -1, -1, 0, 0);

            bool keep = loaded && e != nullptr;
            if (keep) {
                s = ::game::CGameSettings::Current();
                if (s->m_campaignMap == 1 || s->m_editorMap == 1)
                    keep = false;
            }
            if (keep)
                keep = AddOnsPresent(s);

            if (keep) {
                /* the list filter: the flag 0x308 (multiplayer) when ::GuiRefreshRandomMapParameters::Byte76EC() is set, else 0x309 (single player) */
                const bool listed = (::GuiRefreshRandomMapParameters::Byte76EC() != 0) ? (s->m_listAsMultiplayer != 0) : (s->m_listAsSinglePlayer != 0);
                if (!listed) {
                    /* filtered out: the entry stays in its slot and is not counted (the original's behaviour) */
                    continue;
                }

                e->key24 = static_cast<uint32_t>(s->m_mapSize);
                e->key20 = static_cast<uint32_t>(s->m_playerCount);
                e->playerCount = static_cast<uint32_t>(s->m_playerCount);
                e->strB.Assign(path);
                e->cycle = s->m_30c;
                e->listAsMultiplayer = s->m_listAsMultiplayer;
                e->flag30 = s->m_313;
                e->flag32 = s->m_310;
                e->flag33 = s->m_311;
                e->flag31 = (::GuiRefreshRandomMapParameters::Byte76EC() != 0) ? 0 : s->m_312;
                e->flag34 = s->m_314;
                e->flag35 = 0;
                e->reserved3C = 0;
                e->startResourceLevel = s->m_startResourceLevel;
                e->cycleA = (s->m_318 != 0 && s->m_317 != 0) ? 0 : 1;
                e->cycleB = (s->m_317 == 0) ? 1 : 0;
                e->cycleC = (s->m_316 == 0) ? 1 : 0;
                e->setupCount = s->m_setupCount;
                e->strC.Assign(s->m_playerText);

                /* the entry's name: the file's name up to the ".MAP" (found in an upper-case copy; the name keeps its case) */
                char upper[0x200];
                upper[0] = 0;
                AppendText(upper, sizeof upper, fd.name);
                crt_strupr(upper);
                const char *dot = crt_strstr(upper, ".MAP");
                const size_t nameLength = (dot != nullptr) ? static_cast<size_t>(dot - upper) : TextLength(fd.name);
                e->strA.Assign(fd.name, static_cast<unsigned>(nameLength));
                count++;
            } else {
                /* discarded: the entry's strings and the entry are freed, and the slot is cleared (the count is not advanced) */
                if (e != nullptr) {
                    e->strC.Free();
                    e->strB.Free();
                    e->strA.ReleaseShared();
                    util::Free(e);
                }
                CStateLobbyMapSettings::Entries()[count] = nullptr;
            }
        } while (crt_findnext(handle, &fd) != -1);
        crt_findclose(handle);
    }

    CStateLobbyMapSettings::Cursor() = CStateLobbyMapSettings::Entries();
    CStateLobbyMapSettings::Count() = count;
    SortEntries();
    SelectedIndex() = (count == 0) ? -1 : 0;
    SelectEntry(SelectedIndex());
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
    engine::IGuiEngine::Current()->EnableEventInput(true);
    return count;
}

/* 0x4D31C0 (thiscall, one stack argument, ret 4): the selection of list entry index. -1 clears the selection: the selected
 * text (the global 0x7B7714) becomes empty and the selection globals are zeroed. Otherwise the entry's flags are copied
 * to the globals, the map is loaded as the game settings (LoadMap, the result is not used), the buttons 0x9CC of the
 * dialog are set from the settings, the players, teams, minerals and cycle are copied, and the preview of the map is drawn
 * into the owner image 0x9BF. Ends with RefreshEntries. */
void CStateLobbyMapSettings::SelectEntry(int index)
{
    if (index == -1) {
        msvc6::MsvcString empty;
        empty.InitEmpty();
        empty.allocator = static_cast<char>(index);
        empty.Assign("");
        SelectedText().Assign(empty);
        empty.ReleaseShared();

        Flag28() = 0;
        ::game::states::addons::CStateMDRandomMapParameters::Players() = 0;
        ::game::states::addons::CStateMDRandomMapParameters::Teams() = 0;
        ::game::states::addons::CStateMDRandomMapParameters::StartResources() = ::game::StartResourceLevel::None;
        ::game::states::addons::CStateMDRandomMapParameters::Unnamed7710() = 0;
        ::game::states::addons::CStateMDRandomMapParameters::CycleA() = 0;
        Flag25() = 0;
        ::game::states::addons::CStateMDRandomMapParameters::CycleB() = 0;
        ::game::states::addons::CStateMDRandomMapParameters::Cycle() = 0;
        ::game::states::addons::CStateMDRandomMapParameters::ButtonFlags() = 0;
        ::game::states::addons::CStateMDRandomMapParameters::ButtonFlagB() = 0;
        RefreshEntries();
        return;
    }

    CMapEntry *e = CStateLobbyMapSettings::Entries()[index];
    if (e == nullptr) {
        RefreshEntries();
        return;
    }

    using Globals = ::game::states::addons::CStateMDRandomMapParameters;
    Globals::CycleA() = (e->cycleA == 0) ? 1 : 0;
    Flag25() = (e->cycleC == 0) ? 1 : 0;
    Globals::CycleB() = (e->cycleB == 0) ? 1 : 0;

    msvc6::MsvcString name;
    name.InitEmpty();
    name.Assign(e->strB);
    ::game::CGameSettings::Current()->LoadMap(name, 1, 0, 1, 0, ::game::states::addons::CStateMDRandomMapParameters::Unnamed7710(), -1, -1, 0, 0);

    const engine::GuiDialog dlg = ::game::states::menus::CStateMainMenu::CurrentDialog();
    engine::IGuiEngine *gui = engine::IGuiEngine::Current();
    const int ctrl = 0x9CC;
    ::game::CGameSettings *s = ::game::CGameSettings::Current();
    if (s->m_4ae != 0) {
        gui->EnableControl(dlg, ctrl, true);
        gui->SelectControl(dlg, ctrl, true);
        gui->EnableControl(dlg, ctrl, false);
    } else if (s->m_mapData24 == 1) {
        gui->EnableControl(dlg, ctrl, true);
    } else {
        gui->EnableControl(dlg, ctrl, true);
        gui->SelectControl(dlg, ctrl, false);
        gui->EnableControl(dlg, ctrl, false);
    }

    Globals::Players() = s->m_playerCount;
    Globals::Teams() = s->m_teamCount;
    e = CStateLobbyMapSettings::Entries()[index];
    Flag28() = (e->setupCount != 1) ? 1 : 0;
    Globals::StartResources() = e->startResourceLevel;
    Globals::Cycle() = e->cycle;
    SelectedText().Assign(s->m_playerText);
    if (::GuiRefreshRandomMapParameters::Byte76EC() != 0)
        e->flag31 = 0;
    Flag24() = (e->flag33 + e->flag32 + e->flag31 + e->flag30 > 1) ? 1 : 0;

    if (::game::CGameSettings::Current() == nullptr) {
        RefreshEntries();
        return;
    }
    gui->EraseOwnerImage(dialogId, 0x9BF);
    s = ::game::CGameSettings::Current();
    if (s->m_preview == nullptr) {
        RefreshEntries();
        return;
    }

    /* the owner image is locked for the preview: the rect (four ints), the pixels and the pitch are the outputs */
    int rect[4] = {0, 0, 0, 0};
    uint16_t *pixels = nullptr;
    unsigned pitch = 0;
    gui->LockOwnerImage(dialogId, 0x9BF, rect, &pixels, &pitch);
    if (pixels != nullptr) {
        ::game::states::addons::CStateMDRandomMapParameters::RenderPreview(s->m_preview, pixels, pitch, s->m_previewW, s->m_previewH);
        gui->UnlockOwnerImage(dialogId, 0x9BF);
    }
    RefreshEntries();
}

/* 0x4D3710 (thiscall): the sort of the list, then the list refresh 0x53D690 */
void CStateLobbyMapSettings::RefreshEntries()
{
    SortEntries();
    RefreshDialog();
}

}

/* hook entry points: the thiscall ones take the state in ECX, see CStateLobbyConnect.cpp for the pattern */
::game::states::lobby::CStateLobbyMapSettings *CC_THISCALL S4R_CStateLobbyMapSettings_ctor(::game::states::lobby::CStateLobbyMapSettings *self, int flag)
{
    return new (self) ::game::states::lobby::CStateLobbyMapSettings(flag);
}

::game::states::lobby::CStateLobbyMapSettings *CC_THISCALL S4R_CStateLobbyMapSettings_DeletingDtor(::game::states::lobby::CStateLobbyMapSettings *self, int flags)
{
    self->CStateLobbyMapSettings::~CStateLobbyMapSettings();
    if (flags & 1)
        util::Free(self);
    return self;
}

void CC_THISCALL S4R_CStateLobbyMapSettings_dtor(::game::states::lobby::CStateLobbyMapSettings *self)
{
    self->CStateLobbyMapSettings::~CStateLobbyMapSettings();
}

bool CC_THISCALL S4R_CStateLobbyMapSettings_Run(::game::states::lobby::CStateLobbyMapSettings *self)
{
    return self->CStateLobbyMapSettings::Run();
}

void CC_THISCALL S4R_CStateLobbyMapSettings_Open(::game::states::lobby::CStateLobbyMapSettings *self)
{
    self->CStateLobbyMapSettings::Open();
}

void CC_THISCALL S4R_CStateLobbyMapSettings_SortEntries(::game::states::lobby::CStateLobbyMapSettings *self)
{
    self->CStateLobbyMapSettings::SortEntries();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CStateLobbyMapSettings_ClearEntries(::game::states::lobby::CStateLobbyMapSettings *self)
{
    (void)self;
    CStateLobbyMapSettings::ClearEntries();
}

void CC_THISCALL S4R_CStateLobbyMapSettings_FreeEntry(::game::states::lobby::CMapEntry *e)
{
    ::game::states::lobby::CStateLobbyMapSettings::FreeEntry(e);
}

/* 0x4d3780: thunk to CStateLobbyMapSettings::CompareEntries (thiscall, two stack arguments, ret 8; returns the int) */
int CC_THISCALL S4R_CStateLobbyMapSettings_CompareEntries(::game::states::lobby::CStateLobbyMapSettings *self, int first, int second)
{
    const int r = self->CStateLobbyMapSettings::CompareEntries(first, second);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4d1df0: thunk to CStateLobbyMapSettings::ScanMaps (thiscall, no stack arguments, ret 0; returns the count) */
int CC_THISCALL S4R_CStateLobbyMapSettings_ScanMaps(::game::states::lobby::CStateLobbyMapSettings *self)
{
    const int count = self->CStateLobbyMapSettings::ScanMaps();
    S4R_NO_TAIL_JUMP();
    return count;
}

/* 0x4d31c0: thunk to CStateLobbyMapSettings::SelectEntry (thiscall, one stack argument, ret 4) */
void CC_THISCALL S4R_CStateLobbyMapSettings_SelectEntry(::game::states::lobby::CStateLobbyMapSettings *self, int index)
{
    self->CStateLobbyMapSettings::SelectEntry(index);
    S4R_NO_TAIL_JUMP();
}

/* 0x4d3710: thunk to CStateLobbyMapSettings::RefreshEntries (thiscall, no stack arguments) */
void CC_THISCALL S4R_CStateLobbyMapSettings_RefreshEntries(::game::states::lobby::CStateLobbyMapSettings *self)
{
    self->CStateLobbyMapSettings::RefreshEntries();
    S4R_NO_TAIL_JUMP();
}

namespace game::states::lobby {

/* 0x53CF90 (cdecl, no arguments; ret 0). A row is shown when its number (not the entry's index) is below Count(). The original also
 * builds an empty std::string through temporaries under its EH frame and erases it at the end; that has no visible effect. */
void CStateLobbyMapSettings::RefreshList()
{
    /* the controls of a row: name, value at +0x24, player count, three flag icons */
    static constexpr int32_t rows[7][6] = {
        {2417, 2434, 2424, 2453, 2460, 2467},
        {2418, 2435, 2425, 2454, 2461, 2468},
        {2419, 2436, 2426, 2455, 2462, 2469},
        {2420, 2437, 2427, 2456, 2463, 2470},
        {2421, 2438, 2428, 2457, 2464, 2471},
        {2422, 2439, 2429, 2458, 2465, 2472},
        {2423, 2440, 2430, 2459, 2466, 2473},
    };
    ListRedrawing() = 1;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const engine::GuiDialog dialog = ::game::states::menus::CStateMainMenu::CurrentDialog();
    char buf[0x100];
    for (int row = 0; row < LIST_ROWS; ++row) {
        const int32_t *const ctrl = rows[row];
        const int index = ListScroll() + row;
        if (row >= Count()) {
            for (int c = 0; c < 6; ++c)
                gui->SetControlVisibility(dialog, ctrl[c], false);
            continue;
        }
        const CMapEntry *const e = Cursor()[index];
        const int font = index == SelectedIndex() ? 2 : 1;
        const char *const name = e->strA.ptr;
        gui->SetText(dialog, ctrl[0], name != nullptr ? name : msvc6::MsvcString::Nullstr());
        gui->SetControlVisibility(dialog, ctrl[0], true);
        gui->SetFontTemplate(dialog, ctrl[0], font);

        util::FormatText(buf, " %d ", e->key24);
        gui->SetText(dialog, ctrl[1], buf);
        gui->SetControlVisibility(dialog, ctrl[1], true);
        gui->SetFontTemplate(dialog, ctrl[1], font);

        if (e->cycleA == 0)
            util::FormatText(buf, "%d-%d", 1, e->key20);
        else
            util::FormatText(buf, "%d", e->key20);
        gui->SetText(dialog, ctrl[2], buf);
        gui->SetControlVisibility(dialog, ctrl[2], true);
        gui->SetFontTemplate(dialog, ctrl[2], font);

        gui->SetControlVisibility(dialog, ctrl[3], e->flag30 != 0);
        gui->SetControlVisibility(dialog, ctrl[4], (::GuiRefreshRandomMapParameters::Byte76EC() != 0 ? e->flag34 : e->flag31) != 0);
        gui->SetControlVisibility(dialog, ctrl[5], e->flag32 != 0);
    }

    using Globals = ::game::states::addons::CStateMDRandomMapParameters;
    gui->EnableControl(dialog, 0x98A, Globals::CycleA() != 0);
    gui->EnableControl(dialog, 0x989, Globals::CycleA() != 0);
    gui->EnableControl(dialog, 0x98E, Globals::CycleB() != 0);
    gui->EnableControl(dialog, 0x98D, Globals::CycleB() != 0);
    gui->EnableControl(dialog, 0x9B9, Flag25() != 0);
    gui->EnableControl(dialog, 0x9BA, Flag25() != 0);
    gui->EnableControl(dialog, 0x9BB, Flag28() != 0);
    gui->EnableControl(dialog, 0x9BC, Flag28() != 0);
    const bool flag24 = Flag24() != 0;
    ListRedrawing() = 0;
    gui->EnableControl(dialog, 0x9B7, flag24);
    gui->EnableControl(dialog, 0x9B8, Flag24() != 0);
    gui->EnableControl(dialog, 0x981, Count() > 0);
    gui->SetText(dialog, 0x9CA, "");
    gui->SetControlVisibility(dialog, 0x9C9, false);
}

/* 0x53D690 (cdecl, no arguments; ret 0; it reads only globals) */
void CStateLobbyMapSettings::RefreshDialog()
{
    char buf[0x100];
    const wchar_t *const gameName = ::game::states::addons::CStateMDRandomMapParameters::GameName().ptr;
    crt_wcstombs(buf, gameName != nullptr ? gameName : msvc6::MsvcWString::Nullstr(), sizeof buf);
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const engine::GuiDialog dialog = ::game::states::menus::CStateMainMenu::CurrentDialog();
    gui->SetText(dialog, 0x994, buf);

    int modeControl = 0x991;
    if (IsMulti() == 1)
        modeControl = 0x992;
    else if (IsMulti() == 2)
        modeControl = 0x993;
    gui->SelectControl(dialog, modeControl, true);

    S4R_RefreshPlayerTeamLabels();
    RefreshList();

    int mineralsText = 0;
    switch (::game::states::addons::CStateMDRandomMapParameters::StartResources()) {
    case ::game::StartResourceLevel::Few: mineralsText = 0x808; break;
    case ::game::StartResourceLevel::Medium: mineralsText = 0x801; break;
    case ::game::StartResourceLevel::Many: mineralsText = 0x7FE; break;
    default: break;
    }
    if (mineralsText != 0)
        gui->SetText(dialog, 0x9B5, resources::CTextManager::Current()->GetText(mineralsText));

    int cycleText = 0;
    switch (::game::states::addons::CStateMDRandomMapParameters::Cycle()) {
    case 1: cycleText = 0x7F8; break;
    case 2: cycleText = 0x7F9; break;
    case 3: cycleText = 0x7FA; break;
    case 4: cycleText = 0x905; break;
    case 5: cycleText = 0x7FB; break;
    default: break;
    }
    if (cycleText != 0)
        gui->SetText(dialog, 0x9B4, resources::CTextManager::Current()->GetText(cycleText));

    const char *const selected = SelectedText().ptr;
    gui->SetText(dialog, 0x9B6, selected != nullptr ? selected : msvc6::MsvcString::Nullstr());
    const char *const edit = EditText().ptr;
    gui->SetText(dialog, 0x9BE, edit != nullptr ? edit : msvc6::MsvcString::Nullstr());

    const ::game::CGameSettings *const settings = ::game::CGameSettings::Current();
    if (settings->m_4ae != 0) {
        gui->SelectControl(dialog, 0x9CC, true);
        gui->EnableControl(dialog, 0x9CC, false);
    } else if (settings->m_mapData24 == 1) {
        gui->EnableControl(dialog, 0x9CC, true);
    } else {
        gui->EnableControl(dialog, 0x9CC, true);
        gui->SelectControl(dialog, 0x9CC, false);
        gui->EnableControl(dialog, 0x9CC, false);
    }
}

} // namespace game::states::lobby

void CC_CDECL S4R_CStateLobbyMapSettings_RefreshDialog()
{
    ::game::states::lobby::CStateLobbyMapSettings::RefreshDialog();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CStateLobbyMapSettings_RefreshList()
{
    ::game::states::lobby::CStateLobbyMapSettings::RefreshList();
    S4R_NO_TAIL_JUMP();
}
