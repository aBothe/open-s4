/* game/states/lobby/CStateLobbyMapSettings_Events.cpp - 0x4D2690: CStateLobbyMapSettings::HandleEvent, the event handler of
 * the map settings screen (vtable slot 2; thiscall, one argument: the event; ret 4; returns al).
 *
 * Unwind actions of the original's SEH frame (FuncInfo 0x6155A0, four states, no try block):
 *   state 0, 1 and 3: the CEvn_Event object of a SendAMessage (its dtor); kept by SendEvent, which dismisses the guard after a
 *     normal send, as the original never runs the dtor on the normal path;
 *   state 2: the memory of the network object while its constructor runs (freed); kept by StartNetGame.
 * The state variable is -1 for the rest of the function, as in the listing (the object of the global owns the memory then).
 * Names of the globals are those of CStateMDRandomMapParameters (Players, Teams, StartResources, Cycle, CycleA, CycleB, ButtonFlags)
 * and of CStateLobbyMapSettings (Entries, Cursor, SelectedIndex, IsMulti, NetError); the settings fields are the CGameSettings
 * members, the sort key fields are the CMapEntry members. */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/GameState.hpp"
#include "game/SErrorDialogText.hpp"
#include "game/StateList.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/StateFactories.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "game/states/lobby/CMapEntry.hpp"
#include "game/states/lobby/CStateLobbyMapSettings.hpp"
#include "resources/CTextManager.hpp"
#include "util/GameHeap.hpp"

namespace game::states::lobby {

namespace {

using Globals = ::game::states::addons::CStateMDRandomMapParameters;
using ::game::CGameSettings;
using ::game::CGameStateHandler;
using ::game::net::CNetGame;

/* the event types of the handler (the type field of the event) */
constexpr unsigned kEventKey = 0x0D;             /* a key; wParam is the key code */
constexpr unsigned kEventKeyEscape = 0x1B;       /* the key code of ESC */
constexpr unsigned kEventBack = 0x3F;            /* leave the screen: the previous state is pushed */
constexpr unsigned kEventCreateNetGame = 0x40;   /* create the network game */
constexpr unsigned kEventListMode = 0x41;        /* wParam: the list mode (IsMulti); the map list is scanned */
constexpr unsigned kEventSelectEntryStep = 0x42; /* wParam: 0 steps back, else forward, through the setup slots of the entry */
constexpr unsigned kEventTeamSpinner = 0x43;     /* wParam: 0 decrements the teams, else increments them */
constexpr unsigned kEventPlayerSpinner = 0x44;   /* wParam: 0 decrements the players, else increments them */
constexpr unsigned kEventModeCycle = 0x45;       /* wParam: 0 cycles the mode back, else forward */
constexpr unsigned kEventStartResources = 0x46;        /* wParam: 0 decrements the starter goods, else increments them */
constexpr unsigned kEventSelectRow = 0x47;       /* wParam: the list index to select */
constexpr unsigned kEventSortKey = 0x48;         /* wParam: the sort key kind (sortKind) */
constexpr unsigned kEventOption = 0x4B;          /* wParam: the value of the option bit 0 of ButtonFlags */
constexpr unsigned kEventCloseError = 0x72;      /* the network error box is closed */
constexpr unsigned kEventRandomMap = 0x1B69;     /* pushes the random map parameters state */

constexpr int kDialogNetworkError = 0x14;        /* the dialog of the network error (procedure S4R_InGameInfoDialog) */
constexpr unsigned kTextNetworkError = 0x962;    /* the text of the network error */
constexpr int kSoundNetGameCreated = 0x41B;      /* the sound played after the network game is set up (guess: its meaning) */

/* the event is sent with the fields of the inline constructor; the dtor (the import 0x5C10A0) runs only when a throw leaves
 * the send: the guard is dismissed after a normal send, as the listing never calls the dtor on that path */
void SendEvent(engine::CEvn_Event &event)
{
    msvc6::UnwindGuard destroyEvent([&event] { ((void(CC_THISCALL *)(void *))IAT_PTR(0x005C10A0u))(&event); });
    engine::IEventEngine::Current()->SendAMessage(event);
    destroyEvent.Dismiss();
}

/* the list insert of the original (push_back of {factory, param}); StateList::PushBack also counts the node */
void PushState(GameStateFactory factory, int param)
{
    const GameState state = {factory, param};
    ::game::StateList::Instance().PushBack(&state);
}

/* the settings object of the previous screen: its dtor, the free, and the global cleared (only when it exists) */
void DeleteGameSettings()
{
    CGameSettings *old = CGameSettings::Current();
    if (old != nullptr) {
        old->~CGameSettings();
        util::Free(old);
        CGameSettings::Current() = nullptr;
    }
}

/* the two cycle flags of an entry: each is 1 when the entry's byte is 0 */
void ApplyCycleFlags(const CMapEntry *entry)
{
    Globals::CycleA() = (entry->cycleA == 0) ? 1 : 0;
    Globals::CycleB() = (entry->cycleB == 0) ? 1 : 0;
}

/* 0x40 (the part of the listing after the event's test): the network game is created from the menu's flag. Its memory is
 * allocated (state 2 while the constructor runs), the session starts with the host flag set; a failed start with the flag
 * set opens the network error dialog, otherwise the map of the selected entry is loaded as the game settings, the settings
 * take the map screen's values, and the lobby game settings state is pushed. */
void StartNetGame(uint8_t flag, int dialogId)
{
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
    if (CNetGame::Current() != nullptr) {
        CNetGame::Current()->DeletingDestructor(1);
        CNetGame::Current() = nullptr;
    }

    void *netMemory = game_new(0x18);
    CNetGame *net = nullptr;
    msvc6::UnwindGuard freeNetMemory([&netMemory] {
        if (netMemory != nullptr)
            util::Free(netMemory);
    });
    if (netMemory != nullptr)
        net = static_cast<CNetGame *>(S4R_CNetGame_ctor(static_cast<CNetGame *>(netMemory), flag != 0));
    freeNetMemory.Dismiss();

    CNetGame::Current() = net;
    const bool started = S4R_CNetGame_Start(net, true, 0, 0, nullptr);
    if (!started && flag != 0) {
        CStateLobbyMapSettings::NetError() = 1;
        S4R_Trace("GameHost: Unrecoverable network error while starting network for Creating Game!");
        const char *text = resources::CTextManager::Current()->GetText(kTextNetworkError);
        ::game::SErrorDialogText::Text()->Assign(text);
        engine::IGuiEngine *gui = engine::IGuiEngine::Current();
        gui->CloseDialog(dialogId);
        gui->OpenDialog(kDialogNetworkError, (GuiDialogProc)S4R_InGameInfoDialog);
        return;
    }

    /* the map of the selected entry is loaded: the name is the entry's second string; the host address is the network
     * object's (or 127.0.0.1); the AI level is the configured one */
    CMapEntry *entry = CStateLobbyMapSettings::Entries()[CStateLobbyMapSettings::SelectedIndex()];
    msvc6::MsvcString mapName;
    mapName.InitEmpty();
    mapName.Assign(entry->strB);
    const int hostAddress = static_cast<int>(S4R_CNetGame_HostAddress(CNetGame::Current()));
    CGameSettings::Current()->LoadMap(mapName, (flag == 0) ? 1 : 0, hostAddress, 1, 1, 0,
                                      CGameSettings::ConfiguredAILevel(), -1, 0, 0);

    CGameSettings *settings = CGameSettings::Current();
    settings->m_teamCount = Globals::Teams();
    settings->m_sessionPlayerCount = Globals::Players();
    settings->m_playerCount = Globals::Players();
    settings->m_startResourceLevel = Globals::StartResources();
    settings->m_30c = Globals::Cycle();
    settings->m_name.Assign(Globals::GameName());
    settings->m_gameMode = (flag != 0) ? 2 : 1;
    settings->m_campaign = 0;
    const int8_t localPlayerIndex = CGameSettings::FindLocalPlayerIndex();
    if (settings->m_localPlayerIndex == 0xFF)
        settings->m_localPlayerIndex = static_cast<uint8_t>(localPlayerIndex);
    settings->addOnFlags = Globals::ButtonFlags();

    /* the team of every slot is taken modulo the team count (a zero team count faults, as the original does) */
    const unsigned sessionCount = static_cast<unsigned>(settings->m_sessionPlayerCount);
    for (unsigned slot = 0; slot < sessionCount; ++slot)
        settings->m_team[slot] = static_cast<int>(static_cast<unsigned>(settings->m_team[slot]) %
                                                  static_cast<unsigned>(settings->m_teamCount));

    if (Globals::Cycle() == 5) {
        settings->m_2bc = 1;
        settings->m_2c0 = 1;
    }
    if (Globals::Cycle() == 3) {
        /* half of the session's players (rounded up) is the size of every team */
        const unsigned count = static_cast<unsigned>(settings->m_sessionPlayerCount);
        const int half = static_cast<int>((count >> 1) + (count & 1));
        for (unsigned team = 0; team < static_cast<unsigned>(settings->m_teamCount); ++team)
            settings->m_teamSize[team] = half;
    }
    settings->isHost = 1;

    PushState(STATE_NETGAME, 1);
    CGameStateHandler::StateListChanged() = 1;
    S4R_PlayGuiSound(kSoundNetGameCreated, 0);
}

} // namespace

/* 0x4D2690 (thiscall, one argument: the event; ret 4): the events of the map settings screen. Returns true for a handled
 * event (the original returns al = 1 for all of them but the default and the random map case). */
bool CStateLobbyMapSettings::HandleEvent(const engine::CEvn_Event *ev)
{
    switch (ev->type) {
    case kEventKey:
        if (ev->wParam != kEventKeyEscape)
            return true;
        if (NetError() != 0) {
            engine::CEvn_Event event(kEventCloseError, 0, 0);
            SendEvent(event);
        } else {
            engine::CEvn_Event event(kEventBack, 0, 0);
            SendEvent(event);
        }
        return true;

    case kEventBack: {
        /* the previous screen: the local type menu for a local flag 0, else the lobby connect screen */
        if (flag == 0)
            PushState(STATE_LOCAL_TYPE, 1);
        else
            PushState(STATE_LOBBY_CONNECT, 1);
        CGameStateHandler::StateListChanged() = 1;
        DeleteGameSettings();
        return true;
    }

    case kEventCreateNetGame:
        StartNetGame(flag, dialogId);
        return true;

    case kEventListMode:
        Globals::Unnamed7710() = 0;
        IsMulti() = static_cast<int>(ev->wParam);
        Count() = ScanMaps();
        return true;

    case kEventSelectEntryStep: {
        const int selected = SelectedIndex();
        if (ev->wParam != 0) {
            const CMapEntry *entry = Entries()[selected];
            if (Globals::Unnamed7710() == entry->setupCount - 1)
                Globals::Unnamed7710() = 0;
            else
                ++Globals::Unnamed7710();
        } else {
            if (Globals::Unnamed7710() == 0)
                Globals::Unnamed7710() = Entries()[selected]->setupCount - 1;
            else
                --Globals::Unnamed7710();
        }
        SelectEntry(selected);
        return true;
    }

    case kEventTeamSpinner: {
        const int teams = Globals::Teams();
        if (ev->wParam != 0) {
            if (teams == Globals::Players())
                return true;
            if (Globals::Cycle() == 3 && teams >= 2) {
                RefreshEntries();
                return true;
            }
            Globals::Teams() = teams + 1;
            RefreshEntries();
            return true;
        }
        if (teams == 1)
            return true;
        if (Globals::Cycle() != 5 && teams <= 2)
            return true;
        Globals::Teams() = teams - 1;
        RefreshEntries();
        return true;
    }

    case kEventPlayerSpinner: {
        if (ev->wParam != 0) {
            const CMapEntry *entry = Entries()[SelectedIndex()];
            if (Globals::Players() == static_cast<int>(entry->key20))
                return true;
            Globals::Players() = Globals::Players() + 1;
            RefreshEntries();
            return true;
        }
        const int players = Globals::Players();
        if (players == 1)
            return true;
        if (players != 5 && players <= 2)
            return true;
        const int teams = Globals::Teams();
        const int newPlayers = players - 1;
        Globals::Players() = newPlayers;
        if (teams > newPlayers)
            Globals::Teams() = teams - 1;
        RefreshEntries();
        return true;
    }

    case kEventModeCycle: {
        /* the next mode in the direction of the event; the modes 4 and 6 (and any value outside 1..5) are passed over,
         * and the entry of the cursor must carry the flag of its mode, else the next mode is tried. The original loops for
         * ever when no mode has its flag; that is kept. */
        const bool increment = ev->wParam != 0;
        const int selected = SelectedIndex();
        int mode = Globals::Cycle();
        for (;;) {
            if (increment) {
                ++mode;
                if (mode > 6)
                    mode = 1;
            } else {
                --mode;
                if (mode == 0)
                    mode = 5;
            }
            Globals::Cycle() = mode;
            if (static_cast<unsigned>(mode - 1) > 4u || mode == 4)
                continue;

            const CMapEntry *cursorEntry = Cursor()[selected];
            switch (mode) {
            case 1:
                if (cursorEntry->flag30 != 0) {
                    ApplyCycleFlags(Entries()[selected]);
                    const int playerCount = CGameSettings::Current()->m_playerCount;
                    Globals::Teams() = playerCount;
                    Globals::Players() = playerCount;
                    RefreshEntries();
                    return true;
                }
                break;
            case 2:
                if (cursorEntry->flag34 != 0) {
                    ApplyCycleFlags(Entries()[selected]);
                    const int playerCount = CGameSettings::Current()->m_playerCount;
                    Globals::Teams() = playerCount;
                    Globals::Players() = playerCount;
                    RefreshEntries();
                    return true;
                }
                break;
            case 3:
                if (cursorEntry->flag32 != 0) {
                    ApplyCycleFlags(Entries()[selected]);
                    Globals::Teams() = 2;
                    Globals::Players() = CGameSettings::Current()->m_playerCount;
                    RefreshEntries();
                    return true;
                }
                break;
            case 5:
                if (cursorEntry->flag31 != 0) {
                    Globals::CycleA() = 0;
                    Globals::CycleB() = 0;
                    Globals::Teams() = 1;
                    Globals::Players() = 1;
                    RefreshEntries();
                    return true;
                }
                break;
            default:
                break;
            }
        }
    }

    case kEventStartResources:
        if (ev->wParam != 0) {
            if (Globals::StartResources() == ::game::StartResourceLevel::Many)
                return true;
            Globals::StartResources() = static_cast<::game::StartResourceLevel>(static_cast<int>(Globals::StartResources()) + 1);
        } else {
            if (Globals::StartResources() == ::game::StartResourceLevel::Few)
                return true;
            Globals::StartResources() = static_cast<::game::StartResourceLevel>(static_cast<int>(Globals::StartResources()) - 1);
        }
        RefreshEntries();
        return true;

    case kEventSelectRow:
        Globals::Unnamed7710() = 0;
        SelectedIndex() = static_cast<int>(ev->wParam);
        SelectEntry(static_cast<int>(ev->wParam));
        return true;

    case kEventSortKey:
        if (ev->wParam == sortKind) {
            isSortInverted = (isSortInverted == 0) ? 1 : 0;
        } else {
            sortKind = ev->wParam;
            isSortInverted = 1;
        }
        RefreshEntries();
        return true;

    case kEventOption:
        if (ev->wParam != 0)
            Globals::ButtonFlags() = static_cast<uint8_t>(Globals::ButtonFlags() | 1);
        else
            Globals::ButtonFlags() = static_cast<uint8_t>(Globals::ButtonFlags() & 0xFE);
        return true;

    case kEventCloseError:
        /* the error box is closed: the screen is opened again and the back event is sent */
        NetError() = 0;
        engine::IGuiEngine::Current()->CloseDialog(kDialogNetworkError);
        Open();
        {
            engine::CEvn_Event event(kEventBack, 0, 0);
            SendEvent(event);
        }
        return true;

    case kEventRandomMap:
        PushState(&Globals::Create, static_cast<int>(flag));
        CGameStateHandler::StateListChanged() = 1;
        return false;

    default:
        return false;
    }
}

} // namespace game::states::lobby

/* hook entry point: the thiscall one takes the state in ECX (ret 4); the base call is qualified (no virtual dispatch) */
bool CC_THISCALL S4R_CStateLobbyMapSettings_HandleEvent(::game::states::lobby::CStateLobbyMapSettings *self, const engine::CEvn_Event *ev)
{
    const bool handled = self->::game::states::lobby::CStateLobbyMapSettings::HandleEvent(ev);
    S4R_NO_TAIL_JUMP();
    return handled;
}
