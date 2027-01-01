/*
 * CStateMDRandomMapParameters_Event.cpp - the message handler of the random map parameters screen: HandleEvent 0x4DAF60
 * (step 3b of the rebuild). The switch is ported from the disassembly: type 0x0B (Esc, key 0x1B in the low word), the
 * arrows 0x43 (teams), 0x44 (players), 0x45 (map cycle), 0x46 (minerals), the flags 0x4B and 0x4C, 0x72 (network error
 * back), 0x1B6A (leave), 0x1B6B (start), 0x1B6C (back), 0x1B6D-0x1B70 (map size, unk14, land mass, mineral resources arrows),
 * 0x1B71 (new random number), 0x1B74 (generate, the preview). Types 0x1B72 and 0x1B73 and all others return false.
 * The case bodies keep the original's order of stores and calls. Calls into other subsystems stay as calls through
 * their original addresses (the boundary is listed in README.md).
 */
#include "game/CMapGeneratorHost.hpp"
#include "msvc6_heap.h"
#include "game/states/CStateGame_InfoDialog.hpp"
#include "resources/GuiSound.hpp"
#include "util/Traces.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "addons/CMissionCD.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/StateList.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "game/GuiRefreshRandomMapValues.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "resources/CTextManager.hpp"
#include "msvc6.h"
#include "game/GameState.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "game/states/CStateLocalType.hpp"
#include "game/states/lobby/CStateLobbyConnect.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/CStateLobbyMapSettings.hpp"
#include "msvc6_crt.h"
#include "engine/GuiDialog.hpp"

using ::game::StateList;
using ::game::states::addons::CStateMDRandomMapParameters;
using msvc6::MsvcString;
using msvc6::MsvcWString;

/* event types (the dword after the vtable of the CEvn_Event, the switch of HandleEvent) */
#define EVT_KEY              0x0B     /* 0x4DAFB7: a key; the low word of the parameter is the key code (0x1B = Esc) */
#define EVT_KEY_ESC          0x1B
#define EVT_TEAMS            0x43     /* 0x4DB115: the teams arrows (the parameter 0 is the left arrow) */
#define EVT_PLAYERS          0x44     /* 0x4DB182: the players arrows */
#define EVT_MAP_CYCLE        0x45     /* 0x4DB06D: the cycle button (values 1 to 5) */
#define EVT_START_RESOURCES         0x46     /* 0x4DB1CC: the starter goods arrows (Few to Many) */
#define EVT_FLAG_4B          0x4B     /* 0x4DB299: sets bit 0 of the flags byte (0x7B7750) from the parameter */
#define EVT_FLAG_4C          0x4C     /* 0x4DB2C3: sets the bool 0x7B7751 from the parameter */
#define EVT_NET_ERROR_BACK   0x72     /* 0x4DB214: after the network error box: reopen the screen */
#define EVT_LEAVE            0x1B6A   /* 0x4DB2D7: close the screen, push the state that follows it */
#define EVT_START            0x1B6B   /* 0x4DB3D2: the start button (network start, then the settings and the map) */
#define EVT_BACK             0x1B6C   /* 0x4DB845: close the screen, push the state 0x4D18F0 */
#define EVT_MAP_SIZE         0x1B6D   /* 0x4DB8C7: the Map Size arrows (0x100 to 0x400 in steps of 0x40) */
#define EVT_UNK14            0x1B6E   /* 0x4DB908: the value at 0x7B8874 (state +0x14), steps of 1 in 0..3 */
#define EVT_LAND_MASS        0x1B6F   /* 0x4DB94A: the Land Mass arrows (0 to 90 in steps of 10) */
#define EVT_MINERAL_RESOURCES            0x1B70   /* 0x4DB992: the value at 0x7B8870 (state +0x10), steps of 5 in 5..15 */
#define EVT_SEED             0x1B71   /* 0x4DB9CF: a new Random Number (the seed) */
#define EVT_GENERATE         0x1B74   /* 0x4DBA09: the preview of the map (the oval button) */


/* addresses of the original code that this handler calls or uses as factories (the boundary of README.md) */
#define ADDR_MAIN_SCREEN_PROC    ((uintptr_t)S4R_MainScreenDialogProc)   /* the main menu's screens (ShowMainScreen) */
#define ADDR_TRACE_NET_ERROR     reinterpret_cast<uintptr_t>("GameHost: Unrecoverable network error while starting network for Creating Game!")   /* "GameHost: Unrecoverable network error ..." */
#define TEXT_NET_ERROR           0x962        /* the text of the network error (CTextManager, slot 1) */
#define ERROR_DIALOG             engine::GuiDialog::Dialog14         /* dialog 20 */
#define GUI_CTRL_PREVIEW_SET     0x7D6        /* SetImages control of the preview (0x4DBB0E) */

/* the typed cast helpers */
wchar_t *S4R_SaveLoader_CopyWide(wchar_t *dst, const wchar_t *src, unsigned n); /* the hook entry of 0x4C1EB0 (game/savegame/SaveLoader.cpp) */

static game::CGameSettings *Settings() { return ::game::CGameSettings::Current(); }
static CStateMDRandomMapParameters::State &Block() { return CStateMDRandomMapParameters::Block(); }
static StateNode *&StateHead() { return ::game::StateList::Head(); }

static void RefreshGui()
{
    S4R_RefreshRandomMapParameterValues();   /* 0x5478F0 (GuiRefreshRandomMapValues.cpp) */
}

static void CloseScreenDialog()
{
    engine::IGuiEngine::Current()->CloseDialog(::game::states::menus::CStateMainMenu::CurrentDialog());
}

static void ShowMainScreenNone()
{
    ::addons::CMissionCD::Current()->ShowMainScreen(engine::GuiDialog::Dialog00, (int)(uintptr_t)ADDR_MAIN_SCREEN_PROC);
}

/* the event of the original: the event engine's SendAMessage of CEvn_Event(type, 0, 0), handled 0 */
static void SendEventOf(unsigned type)
{
    engine::CEvn_Event ev(type, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* queue a state (the inlined std::list::insert at the end of the original: the node, the value and the count) */
static void QueueState(GameStateFactory factory, int param)
{
    ::game::CGameStateHandler::PushStateInlined(factory, param);
    ::game::CGameStateHandler::StateListChanged() = 1;
}

/* the queue insert through the list's own helpers at 0x4C0200 (S4R_StateNode_New) and 0x4C0230, as the original's 0x4DB30E / 0x4DB342 */
static void QueueStateBoundary(GameStateFactory factory, int param)
{
    StateNode *head = StateHead();
    GameState state = {factory, param};
    StateNode *node = ::game::S4R_StateNode_New(head, head->prev);
    head->prev = node;
    node->prev->next = node;
    ::game::S4R_GameState_Copy(&node->value, &state);
    ::game::StateList::Count() = ::game::StateList::Count() + 1;
    ::game::CGameStateHandler::StateListChanged() = 1;
}

/* 0x4DAF60 cases: the arrows and flags change the settings globals; the refresh is 0x5478F0 */

/* 0x4DB115 (type 0x43): the teams. A parameter of 0 is the left arrow. */
static bool HandleTeams(const engine::CEvn_Event *ev)
{
    if (ev->wParam == 0) {                         /* 0x4DB172 */
        if (CStateMDRandomMapParameters::Teams() == 2)
            return true;
        CStateMDRandomMapParameters::Teams()--;                               /* 0x4DB1BA: dec [0x7B7700] (not "> 2": a value of 1 becomes 0, kept) */
        RefreshGui();
        return true;
    }
    if (CStateMDRandomMapParameters::Teams() == CStateMDRandomMapParameters::Players())                  /* 0x4DB127: teams == players: nothing changes, no refresh */
        return true;
    int cycle = CStateMDRandomMapParameters::Cycle();
    if (cycle - 1 == 0) {                          /* 0x4DB15A (cycle 1): up to 8 */
        if (CStateMDRandomMapParameters::Teams() < 8)
            CStateMDRandomMapParameters::Teams()++;
    } else if (cycle - 3 == 0) {                   /* 0x4DB143 (cycle 3): up to 2 */
        if (CStateMDRandomMapParameters::Teams() < 2)
            CStateMDRandomMapParameters::Teams()++;
    }
    RefreshGui();                                  /* 0x4DB1C0 */
    return true;
}

/* 0x4DB182 (type 0x44): the players. */
static bool HandlePlayers(const engine::CEvn_Event *ev)
{
    if (ev->wParam != 0) {                         /* 0x4DB18C */
        if (CStateMDRandomMapParameters::Players() < 8)
            CStateMDRandomMapParameters::Players()++;
        RefreshGui();
        return true;
    }
    if (CStateMDRandomMapParameters::Players() > 2) {                         /* 0x4DB1A5: the left arrow above 2 */
        int players = CStateMDRandomMapParameters::Players() - 1;
        CStateMDRandomMapParameters::Players() = players;
        if (CStateMDRandomMapParameters::Teams() > players)                   /* 0x4DB1B1: the teams follow the players */
            CStateMDRandomMapParameters::Teams()--;                           /* 0x4DB1BA */
    }
    RefreshGui();
    return true;
}

/* 0x4DB06D (type 0x45): the cycle. The loop of the original (0x4DB077 is its top): a parameter of 0 steps down, anything
 * else steps up over the values 1..6; the values 2, 4, 6 and 0 step again; 1 and 3 set the flags, 5 sets them with the
 * flag of the screen (0) or steps again (not 0). */
static bool HandleMapCycle(CStateMDRandomMapParameters *self, const engine::CEvn_Event *ev)
{
    int value = CStateMDRandomMapParameters::Cycle();
    for (;;) {
        if (ev->wParam == 0) {                     /* 0x4DB08D: dec */
            value--;
            CStateMDRandomMapParameters::Cycle() = value;
            if (value == 0) {                      /* 0x4DB093: jne skips this */
                value = 5;
                CStateMDRandomMapParameters::Cycle() = value;
            }
        } else {                                   /* 0x4DB07E: inc */
            value++;
            CStateMDRandomMapParameters::Cycle() = value;
            if (value > 6) {                       /* 0x4DB089 */
                value = 1;
                CStateMDRandomMapParameters::Cycle() = value;
            }
        }
        switch (value) {                           /* 0x4DB09F: ecx = value - 1, values 1..5 in the table */
        case 1:                                    /* 0x4DB0B7 */
            CStateMDRandomMapParameters::CycleA() = 1;
            CStateMDRandomMapParameters::CycleB() = 1;
            goto tailTeams2;
        case 3:                                    /* 0x4DB0C5 */
            CStateMDRandomMapParameters::CycleA() = 1;
            CStateMDRandomMapParameters::CycleB() = 0;
            goto tailTeams2;
        case 5:                                    /* 0x4DB0AE */
            if (self->m_flag == 0)                 /* 0x4DB0EF */
                goto tailTeams1;
            continue;                              /* 0x4DB077 */
        default:                                   /* 2, 4 and 6: 0x4DB077 */
            continue;
        }
    }
tailTeams2:                                        /* 0x4DB0D2 */
    CStateMDRandomMapParameters::Teams() = 2;
    CStateMDRandomMapParameters::Players() = 2;
    RefreshGui();
    return true;
tailTeams1:                                        /* 0x4DB0EF */
    CStateMDRandomMapParameters::CycleA() = 0;
    CStateMDRandomMapParameters::CycleB() = 0;
    CStateMDRandomMapParameters::Teams() = 1;
    CStateMDRandomMapParameters::Players() = 1;
    RefreshGui();
    return true;
}

/* 0x4DB1CC (type 0x46): the starter goods, Few to Many */
static bool HandleStartResources(const engine::CEvn_Event *ev)
{
    if (ev->wParam != 0) {
        if (CStateMDRandomMapParameters::StartResources() == ::game::StartResourceLevel::Many)                     /* 0x4DB1D7: no refresh at the limit */
            return true;
        CStateMDRandomMapParameters::StartResources() = static_cast<::game::StartResourceLevel>(static_cast<int>(CStateMDRandomMapParameters::StartResources()) + 1);
    } else {
        if (CStateMDRandomMapParameters::StartResources() == ::game::StartResourceLevel::Few)                     /* 0x4DB1F6: no refresh at the limit */
            return true;
        CStateMDRandomMapParameters::StartResources() = static_cast<::game::StartResourceLevel>(static_cast<int>(CStateMDRandomMapParameters::StartResources()) - 1);
    }
    RefreshGui();
    return true;
}

/* 0x4DB299 (type 0x4B): bit 0 of the flags byte follows the parameter (no refresh) */
static bool HandleFlag4B(const engine::CEvn_Event *ev)
{
    uint8_t flags = CStateMDRandomMapParameters::ButtonFlags();
    if (ev->wParam != 0)
        flags |= 1;
    else
        flags &= 0xFE;
    CStateMDRandomMapParameters::ButtonFlags() = flags;
    return true;
}

/* 0x4DB2C3 (type 0x4C): the bool follows the parameter (no refresh) */
static bool HandleFlag4C(const engine::CEvn_Event *ev)
{
    CStateMDRandomMapParameters::ButtonFlagB() = (ev->wParam != 0) ? 1 : 0;
    return true;
}

/* 0x4DB214 (type 0x72): after the network error box, the screen is shown again and the leave event follows */
static bool HandleNetErrorBack(CStateMDRandomMapParameters *self)
{
    CStateMDRandomMapParameters::NetErrorShown() = 0;
    engine::IGuiEngine::Current()->CloseDialog(ERROR_DIALOG);
    ::addons::CMissionCD::Current()->ShowStartScreen(::game::states::menus::CStateMainMenu::CurrentDialog(), (int)(uintptr_t)&S4R_CStateMDRandomMapParameters_DialogProcedure);
    self->Open();
    SendEventOf(EVT_LEAVE);
    return true;
}

/* 0x4DB2D7 (type 0x1B6A): the screen closes. The state that follows is queued (flag 0: the local type, else 0x4CBEF0)
 * and the settings are freed. */
static bool HandleLeave(CStateMDRandomMapParameters *self)
{
    static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0())->CallReleaseOwned();
    CloseScreenDialog();
    ShowMainScreenNone();                          /* 0x4DB300: push 0, push 0x540420 on the dialog object */
    if (self->m_flag == 0)                         /* 0x4DB307 */
        QueueStateBoundary(&::game::states::campaigns::CStateLocalType::Create, 1);   /* 0x4DB30E */
    else
        QueueStateBoundary(&::game::states::lobby::CStateLobbyConnect::Create, 1);    /* 0x4DB342 */
    DeleteGameSettings();                          /* 0x4DB39C: the settings object and its pointer (0x7B65C0) */
    return true;
}

/* the network start (0x4DB3D2): the cursor, the old net game, the new one, and the start of the session. */
static bool StartGame(CStateMDRandomMapParameters *self, uint8_t netByte);

/* 0x4DB3D2 (type 0x1B6B): the start button */
static bool HandleStart(CStateMDRandomMapParameters *self)
{
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);   /* 0x4DB3D2 */
    game::net::CNetGame *old = ::game::net::CNetGame::Current();
    if (old != nullptr) {                          /* 0x4DB3E2 */
        old->DeletingDestructor(1);                   /* slot 0 */
        ::game::net::CNetGame::Current() = nullptr;
    }
    void *mem = game_new(0x18);                    /* 0x4DB3FA: the net game object (0x18 bytes) */
    game::net::CNetGame *net = nullptr;
    if (mem != nullptr)                            /* 0x4DB404 */
        net = static_cast<game::net::CNetGame *>(S4R_CNetGame_ctor(reinterpret_cast<game::net::CNetGame *>(mem), self->m_flag != 0));
    ::game::net::CNetGame::Current() = net;          /* 0x4DB438 */
    uint8_t netByte = (uint8_t)(uintptr_t)mem;     /* the byte the original stores at [esp+0x84] (the pointer's low byte) */
    bool ok = S4R_CNetGame_Start(net, true, 0, 0, nullptr);
    if (ok)                                        /* 0x4DB442 */
        return StartGame(self, netByte);
    if (self->m_flag == 0)                         /* 0x4DB44D: single player goes on */
        return StartGame(self, netByte);

    /* 0x4DB455: the network start failed for a creating game: the error box (dialog 20) with the text of the error */
    CStateMDRandomMapParameters::NetErrorShown() = 1;                         /* 0x4DB45A */
    S4R_Trace((const char *)ADDR_TRACE_NET_ERROR); /* 0x4DB461: the trace line (0x4F69B0) */
    const char *text = ::resources::CTextManager::Current()->GetText(TEXT_NET_ERROR);   /* 0x4DB466: slot 1 of the text table */
    ::game::SErrorDialogText::Text()->Assign(text, (unsigned)strlen(text));   /* 0x4DB49B-0x4DB4BD: the string of the error box */
    CloseScreenDialog();                           /* 0x4DB4CE */
    ShowMainScreenNone();                          /* 0x4DB4DA */
    engine::IGuiEngine::Current()->OpenDialog(ERROR_DIALOG, (GuiDialogProc)S4R_InGameInfoDialog);   /* 0x4DB4F2: the rebuilt 0x53EF70 */
    return true;
}

/* 0x4DB4FF: the settings are filled from the screen and the map is made (flag 0 or the network started) */
static bool StartGame(CStateMDRandomMapParameters *self, uint8_t netByte)
{
    /* the local string of the map name: {netByte, 0, 0, 0} for the slot 10 to fill (0x4DB506-0x4DB516) */
    MsvcString name;
    name.allocator = (char)netByte;
    name.ptr = nullptr;
    name.len = 0;
    name.res = 0;
    /* g_pObj_65D6D0 slot 10 (0x4DB520): the name and the block */
    static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0())->CallFormatSettingsName(&name, reinterpret_cast<const CRandomMaps::Settings *>(&CStateMDRandomMapParameters::Block()));
    int aiLevel = S4R_CGameHost_AILevel();   /* 0x4DB53A */
    int address = static_cast<int>(S4R_CNetGame_HostAddress(::game::net::CNetGame::Current()));   /* 0x4DB549 */
    int human = (self->m_flag == 0) ? 1 : 0;       /* 0x4DB54E: sete on the flag */
    MsvcString copy;
    copy.InitCopy(name);                /* 0x4DB56B: the name is copied by value for LoadMap */
    /* 0x4DB577: LoadMap(name, human, address, 1, 1, 1, aiLevel, -1, 1, 1) on the settings */
    Settings()->LoadMap(copy, human, address, 1, 1, 1, aiLevel, -1, 1, 1);

    game::CGameSettings *set = Settings();
    set->m_teamCount = CStateMDRandomMapParameters::Teams();                  /* 0x4DB57C: +0x30 */
    set->m_sessionPlayerCount = CStateMDRandomMapParameters::Players();                      /* 0x4DB58A: +0x58 */
    set->m_playerCount = CStateMDRandomMapParameters::Players();              /* 0x4DB598: +0x300 */
    set->m_startResourceLevel = CStateMDRandomMapParameters::StartResources();               /* 0x4DB5AA: +0x28 */
    set->m_30c = CStateMDRandomMapParameters::Cycle();                        /* 0x4DB5B8: +0x30C */
    set->m_sessionPlayerCount = CStateMDRandomMapParameters::Players();                      /* 0x4DB5C9 */

    /* 0x4DB5DD: the name of the screen (GameName) is assigned to the settings' name (std::wstring assign) */
    {
        MsvcWString *dst = &set->m_name;
        const MsvcWString &src = CStateMDRandomMapParameters::GameName();
        unsigned count = src.len;
        if (msvc6::MsvcWString::npos < count)
            count = msvc6::MsvcWString::npos;
        bool done = false;
        if (dst == (MsvcWString *)&CStateMDRandomMapParameters::GameName()) {
            /* the original's self-assignment branch (0x4DB5F9): never taken, the settings are on the heap */
            done = true;
        } else if (count > 0 && count == src.len) {   /* 0x4DB614-0x4DB61A */
            const wchar_t *p = (src.ptr != nullptr) ? src.ptr : msvc6::MsvcWString::Nullstr();   /* 0x4DB61C */
            if (((const uint8_t *)p)[-1] < 0xFE) {  /* 0x4DB62A: the shared buffer of the source is taken */
                dst->Tidy(true);          /* 0x4DB630 */
                p = (src.ptr != nullptr) ? src.ptr : msvc6::MsvcWString::Nullstr();
                dst->ptr = (wchar_t *)p;
                dst->len = src.len;
                dst->res = src.res;
                ((uint8_t *)p)[-1]++;              /* 0x4DB65D: the reference count (the byte before the buffer) */
                done = true;
            }
        }
        if (!done) {                               /* 0x4DB667: grow and copy */
            if (dst->Grow(count, true)) {
                const wchar_t *p = (src.ptr != nullptr) ? src.ptr : msvc6::MsvcWString::Nullstr();
                S4R_SaveLoader_CopyWide(dst->ptr, p, count); /* 0x4C1EB0, returns dst (not used here) */
                dst->len = count;
                dst->ptr[count] = 0;               /* 0x4DB698: the terminator (bx = 0) */
            }
        }
    }

    set = Settings();
    set->m_gameMode = (self->m_flag != 0) ? 2 : 1; /* 0x4DB69C: edx = (flag != 0) + 1 */
    set->m_campaign = 0;                           /* 0x4DB6B8 (ebx, zero) */
    uint8_t localPlayer = (uint8_t)game::CGameSettings::FindLocalPlayerIndex();   /* 0x4DB6BE: the index from 0x4F1530 */
    if (Settings()->m_localPlayerIndex == 0xFF)                 /* 0x4DB6C9 */
        Settings()->m_localPlayerIndex = localPlayer;
    Settings()->addOnFlags = CStateMDRandomMapParameters::ButtonFlags();                 /* 0x4DB6E6 */
    Settings()->m_4b1 = CStateMDRandomMapParameters::ButtonFlagB();                 /* 0x4DB6F7 */

    /* 0x4DB700: the team of each player is the remainder by the teams (the division by the teams, kept) */
    if (Settings()->m_sessionPlayerCount > 0) {
        int players = Settings()->m_sessionPlayerCount;
        /* bug of the original fixed: a team count of 0 divided by zero */
        for (int i = 0; Settings()->m_teamCount != 0 && i < players; i++) {
            unsigned team = (unsigned)Settings()->m_team[i];
            Settings()->m_team[i] = (int)(team % (unsigned)Settings()->m_teamCount);
        }
    }
    if (CStateMDRandomMapParameters::Cycle() == 5) {                          /* 0x4DB728 */
        Settings()->m_2bc = 1;
        Settings()->m_2c0 = 1;
    }
    if (CStateMDRandomMapParameters::Cycle() == 3) {                          /* 0x4DB74E */
        int players = Settings()->m_sessionPlayerCount;
        unsigned half = ((unsigned)players >> 1) + ((unsigned)players & 1);
        int teams = Settings()->m_teamCount;
        if (teams > 0) {
            for (int t = 0; t < teams; t++)
                Settings()->m_teamSize[t] = (int)half;
        }
    }
    Settings()->isHost = 1;                         /* 0x4DB783 */

    CloseScreenDialog();                           /* 0x4DB78A */
    ShowMainScreenNone();                          /* 0x4DB79D */
    QueueState(&::game::states::lobby::CStateLobbyGameSettings::Create, 1);   /* 0x4DB7AE: the queue */
    ::game::CGameStateHandler::StateListChanged() = 1;                        /* 0x4DB806 */
    S4R_PlayGuiSound(0x41B, 0);   /* 0x4DB80D */
    name.Free();                                   /* 0x4DB812: the local name is released */
    return true;
}

/* 0x4DB845 (type 0x1B6C): Back: the dialog closes and the state 0x4D18F0 with the flag is queued */
static bool HandleBack(CStateMDRandomMapParameters *self)
{
    CloseScreenDialog();
    ShowMainScreenNone();
    QueueState(&::game::states::lobby::CStateLobbyMapSettings::Create, self->m_flag);
    return true;
}

/* 0x4DB8C7 (type 0x1B6D): the Map Size arrows (0x100 .. 0x400) */
static bool HandleMapSize(const engine::CEvn_Event *ev)
{
    int size = Block().mapSize;
    if (ev->wParam != 0) {
        if (size < 0x400) {
            Block().mapSize = size + 0x40;
            RefreshGui();
            return true;
        }
        RefreshGui();
        return true;
    }
    if (size > 0x100)
        Block().mapSize = size - 0x40;
    RefreshGui();
    return true;
}

/* 0x4DB908 (type 0x1B6E): the value at state +0x14 (its low two bits are the step of the original) */
static bool HandleUnk14(const engine::CEvn_Event *ev)
{
    if (ev->wParam != 0) {
        if ((Block().unk14 & 3) < 3)
            Block().unk14++;                       /* the whole dword is incremented, as the original does */
        RefreshGui();
        return true;
    }
    if ((Block().unk14 & 3) != 0)
        Block().unk14--;
    RefreshGui();
    return true;
}

/* 0x4DB94A (type 0x1B6F): the Land Mass arrows, 0 to 90 */
static bool HandleLandMass(const engine::CEvn_Event *ev)
{
    if (ev->wParam != 0) {
        if (Block().landMass < 0x5A)
            Block().landMass += 10;
        RefreshGui();
        return true;
    }
    if (Block().landMass > 10)
        Block().landMass -= 10;
    RefreshGui();
    return true;
}

/* 0x4DB992 (type 0x1B70): the value at state +0x10, 5 to 15 */
static bool HandleMineralResources(const engine::CEvn_Event *ev)
{
    if (ev->wParam != 0) {
        if (Block().mineralResources < ::game::MineralResourceLevel::High)
            Block().mineralResources = static_cast<::game::MineralResourceLevel>(static_cast<uint32_t>(Block().mineralResources) + 5u);
        RefreshGui();
        return true;
    }
    if (Block().mineralResources > ::game::MineralResourceLevel::Low)
        Block().mineralResources = static_cast<::game::MineralResourceLevel>(static_cast<uint32_t>(Block().mineralResources) - 5u);
    RefreshGui();
    return true;
}

/* 0x4DB9CF (type 0x1B71): a new Random Number (rand() * 32767 + rand(), modulo 1000000 as the constructor) */
static bool HandleSeed()
{
    uint32_t r1 = (uint32_t)crt_rand();
    uint32_t part = r1 * 32767u;
    uint32_t r2 = (uint32_t)crt_rand();
    Block().seed = (part + r2) % 1000000u;         /* 0x4DB9F3: the 64-bit remainder by 0xF4240 */
    RefreshGui();
    return true;
}

/* 0x4DBA09 (type 0x1B74): the preview. A temporary settings object is filled from the map of slot 15, the preview is drawn
 * with it, and the settings are restored (the old pointer is put back before the image is set). */
static bool HandleGenerate(CStateMDRandomMapParameters *self)
{
    auto *info = reinterpret_cast<const ::CMapGeneratorHost::PreviewInfo *>(static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0())->CallReturnDword08Plus0xC4IfFlag04());   /* 0x4DBA11 */
    if (info == nullptr)
        return true;
    game::CGameSettings *old = Settings();         /* 0x4DBA21: [esp+0x18] keeps it */
    void *mem = game_new(0x4C4);
    game::CGameSettings *temp = nullptr;
    if (mem != nullptr) {
        temp = new (mem) game::CGameSettings;      /* 0x4DBA4D: the constructor 0x4ED920 */
    }
    ::game::CGameSettings::Current() = temp;         /* 0x4DBA56 */

    int players = info->players;                   /* the map's player count (record +0x10) */
    for (int i = 0; i < players; i++) {            /* 0x4DBA84 */
        const int32_t *src18 = &info->tableA[1];
        const int32_t *src3c = &info->tableB[1];
        int *dst0ec = Settings()->m_startX;   /* m_startX: copied from the record's +0x18 array */
        int *dst110 = Settings()->m_startY;  /* m_startY: copied from the record's +0x3c array */
        dst0ec[i] = src18[i];
        dst110[i] = src3c[i];
    }
    Settings()->m_mapSize = info->mapSize;         /* 0x4DBAB6: +0x20 */
    Settings()->m_sessionPlayerCount = players;                   /* 0x4DBABB: +0x58 */

    self->DrawPreview();                            /* 0x4DBACD: the preview (0x4DBC90) */

    game::CGameSettings *tmp = Settings();         /* 0x4DBAD4: the temporary one is freed */
    if (tmp != nullptr) {
        tmp->~CGameSettings();
        game_delete(tmp);
    }
    ::game::CGameSettings::Current() = old;          /* 0x4DBB09: the old pointer is put back */
    engine::IGuiEngine::Current()->SetImages(::game::states::menus::CStateMainMenu::CurrentDialog(), GUI_CTRL_PREVIEW_SET, 0x1E, 0x1E);   /* 0x4DBB0E */
    return true;
}

/* the message-handler entry: the case of the event type, as the original's index table */
static bool HandleRandomMapEvent(CStateMDRandomMapParameters *self, const engine::CEvn_Event *ev)
{
    unsigned type = ev->type;
    if (type > EVT_LEAVE) {                        /* 0x4DAF90 */
        switch (type) {
        case EVT_START:      return HandleStart(self);
        case EVT_BACK:       return HandleBack(self);
        case EVT_MAP_SIZE:   return HandleMapSize(ev);
        case EVT_UNK14:      return HandleUnk14(ev);
        case EVT_LAND_MASS:  return HandleLandMass(ev);
        case EVT_MINERAL_RESOURCES:      return HandleMineralResources(ev);
        case EVT_SEED:       return HandleSeed();
        case EVT_GENERATE:   return HandleGenerate(self);
        default:             return false;         /* 0x4DBB18: the types 0x1B72 and 0x1B73, and all others */
        }
    }
    if (type == EVT_LEAVE)                         /* 0x4DAF96: je 0x4DB2D7 */
        return HandleLeave(self);
    switch (type) {
    case EVT_KEY:
        if ((ev->wParam & 0xFFFF) != EVT_KEY_ESC)
            return false;
        if (CStateMDRandomMapParameters::NetErrorShown() == 0) {              /* 0x4DB027 */
            SendEventOf(EVT_LEAVE);
            return true;
        }
        SendEventOf(EVT_NET_ERROR_BACK);           /* 0x4DB010: the error box is shown */
        return true;
    case EVT_TEAMS:      return HandleTeams(ev);
    case EVT_PLAYERS:    return HandlePlayers(ev);
    case EVT_MAP_CYCLE:  return HandleMapCycle(self, ev);
    case EVT_START_RESOURCES:   return HandleStartResources(ev);
    case EVT_FLAG_4B:    return HandleFlag4B(ev);
    case EVT_FLAG_4C:    return HandleFlag4C(ev);
    case EVT_NET_ERROR_BACK: return HandleNetErrorBack(self);
    default:             return false;
    }
}

/* 0x4DAF60: the handler of CStateMDRandomMapParameters (the vtable slot points here; the hook replaces the entry) */
bool CStateMDRandomMapParameters::HandleEvent(const engine::CEvn_Event *ev)
{
    return HandleRandomMapEvent(this, ev);
}

/* hook entry point (thiscall, ret 4) */
bool CC_THISCALL S4R_CStateMDRandomMapParameters_HandleEvent(CStateMDRandomMapParameters *self, const engine::CEvn_Event *ev)
{
    return self->CStateMDRandomMapParameters::HandleEvent(ev);
}
