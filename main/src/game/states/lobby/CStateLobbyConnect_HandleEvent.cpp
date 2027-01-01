/**
 * @file CStateLobbyConnect_HandleEvent.cpp
 * @brief CStateLobbyConnect::HandleEvent (0x4CC4A0): the keys and the join, create, search and back commands of the lobby connect screen
 * @details
 *   0x4CC4A0 (thiscall, one argument: the event; ret 4; returns al). The event type selects the case:
 *   0x0D a key (wParam is the key; Esc goes back, or closes the error when one is shown), 0x3A back to the multiplayer type
 *   menu, 0x3C join the session, 0x3D create a game, 0x3E search for games, 0x72 close the error and reopen this screen.
 *   Every other type returns false. Every handled case returns true.
 *   The command numbers are the ones the buttons send (LobbyButton in CStateLobbyConnect.cpp): 0x8E1 back, 0x8E4 search,
 *   0x907 create. 0x3C is sent by SetScrollTarget (CStateLobbyConnect.cpp) when a session row is clicked (buttons 0x8E5 to
 *   0x8EC); the row's index is ScrollTarget().
 *   The original's exception frame (handler 0x5B7CC5, FuncInfo 0x615070) has seven unwind states. The ones with an action are
 *   kept as a state number in the join and search paths: 2 and 3 free the net object's memory, 4 the settings' memory, 5 the
 *   title string. The states 0, 1 and 6 destroy a CEvn_Event, which only stores its vtable and is not reproduced.
 *   Kept from the original: the session index is not checked against the 20 sessions (ScrollTarget() is used as it is).
 *   The net object's memory state ends with its constructor.
 *   Checked against the listing case by case; in the game the create path ran (join and search were not checked).
 */

#include "msvc6.h"
#include "msvc6_heap.h"
#include "config/CConfigManager.hpp"
#include "game/states/CStateGame_InfoDialog.hpp"
#include "resources/GuiSound.hpp"
#include "util/Traces.hpp"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/SErrorDialogText.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/lobby/CLobbySession.hpp"
#include "game/states/lobby/CStateLobbyConnect.hpp"
#include "game/states/lobby/CStateLobbyMapSettings.hpp"
#include "game/states/lobby/CStateLobbyMultiplayerType.hpp"
#include "resources/CTextManager.hpp"
#include "engine/GuiDialog.hpp"

namespace game::states::lobby {

namespace {

constexpr unsigned kMessageKey = 0x0D;        /* the key message: wParam is the key */
constexpr unsigned kKeyEscape = 0x1B;         /* VK_ESCAPE */
constexpr unsigned kCommandBack = 0x3A;       /* back to the multiplayer type menu (button 0x8E1) */
constexpr unsigned kCommandJoin = 0x3C;       /* join the session of the clicked row (SetScrollTarget) */
constexpr unsigned kCommandCreate = 0x3D;     /* create a game (button 0x907) */
constexpr unsigned kCommandSearch = 0x3E;     /* search for games (button 0x8E4) */
constexpr unsigned kCommandCloseError = 0x72; /* close the error dialog and reopen this screen */
constexpr engine::GuiDialog kDialogConnect = engine::GuiDialog::Dialog02;             /* this screen's dialog */
constexpr engine::GuiDialog kDialogErrorInfo = engine::GuiDialog::Dialog14;        /* the error dialog (its procedure 0x53EF70) */
constexpr int kTextNetworkStartFailed = 0x962;
constexpr int kSoundNetworkError = 0x416;
constexpr int kSoundSessionSelected = 0x400;
constexpr int kNetGameSize = 0x18;            /* CNetGame object size */
constexpr int kGameSettingsSize = 0x4C4;      /* CGameSettings object size */

/* the unwind states of the join and search paths (the listing's [esp+0x80]) that own a resource */
constexpr int kUnwindNone = -1;
constexpr int kUnwindNetMemory = 3;          /* the net object's block, from its allocation to the end of the join's LoadMap */
constexpr int kUnwindSettingsMemory = 4;     /* the settings' block, from its allocation to its constructor */
constexpr int kUnwindTitle = 5;              /* the title string of the save file, while it is assigned */

/* a copy of a std::string as the original makes it: the allocator byte of the source, then _Tidy(false) and assign(source, 0, npos) */
msvc6::MsvcString CopyNarrow(const msvc6::MsvcString &source)
{
    msvc6::MsvcString copy;
    copy.InitEmpty();
    copy.allocator = source.allocator;
    copy.Assign(source);
    return copy;
}

/* the same for a std::wstring */
msvc6::MsvcWString CopyWide(const msvc6::MsvcWString &source)
{
    msvc6::MsvcWString copy;
    copy.InitEmpty();
    copy.allocator = source.allocator;
    copy.Assign(source);
    return copy;
}

/* the session of the clicked row: ScrollTarget() is read where the original reads it */
CLobbySession &SelectedSession(CStateLobbyConnect &state)
{
    return state.sessions[CStateLobbyConnect::ScrollTarget()];
}

/* g_pEventEngine->SendAMessage(CEvn_Event(type, 0, 0)) */
void SendEvent(unsigned type)
{
    engine::CEvn_Event event(type, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
}

/* a new net object (0x18 bytes, its ctor with flag 1) is kept in CNetGame::Current() before it is started */
game::net::CNetGame *MakeNetGame(void *memory)
{
    game::net::CNetGame *netGame = nullptr;
    if (memory != nullptr)
        netGame = static_cast<game::net::CNetGame *>(S4R_CNetGame_ctor(static_cast<game::net::CNetGame *>(memory), true));
    game::net::CNetGame::Current() = netGame;
    return netGame;
}

/* the net object goes through its deleting destructor (vtable slot 0, flag 1); CNetGame::Current() is cleared */
void DeleteNetGame()
{
    game::net::CNetGame *netGame = game::net::CNetGame::Current();
    if (netGame != nullptr) {
        netGame->DeletingDestructor(1);
    }
    game::net::CNetGame::Current() = nullptr;
}

/* the settings object is destroyed (S4R_CGameSettings_dtor) and freed; CGameSettings::Current() is cleared */
void DeleteGameSettings()
{
    game::CGameSettings *settings = game::CGameSettings::Current();
    if (settings != nullptr) {
        S4R_CGameSettings_dtor(settings);
        util::Free(settings);
    }
    game::CGameSettings::Current() = nullptr;
}

/* std::string::append(".exe") on the title: the buffer grows to len + 4 (keep), then the four bytes and the terminator */
void AppendExtension(msvc6::MsvcString &title)
{
    constexpr unsigned kExtensionLength = 4;
    const unsigned oldLength = title.len;
    const unsigned newLength = oldLength + kExtensionLength;
    if (title.Grow(newLength, false)) {
        __builtin_memcpy(title.ptr + oldLength, ".exe", kExtensionLength);
        title.len = newLength;
        title.ptr[newLength] = 0;
    }
}

/* 0x4CCC20 (CNetGame::ResolveHostName, thiscall, the name as one argument by value, ret 0x10; returns eax). Its result is the code
 * that ErrorCode() keeps and that the sound 0x416 takes as its flag. */
uint32_t CallNetNameCode(game::net::CNetGame *netGame, msvc6::MsvcString name)
{
    return netGame->ResolveHostName(name);
}

/* 0x3A: the multiplayer type menu is pushed (param 1) and the list is changed; the net object and the settings are dropped */
void BackToMultiplayerType()
{
    game::CGameStateHandler::PushState(&::game::states::lobby::CStateLobbyMultiplayerType::Create, 1);
    game::CGameStateHandler::StateListChanged() = 1;
    DeleteNetGame();
    DeleteGameSettings();
}

/* 0x3D: the settings are dropped, the player's name is set, the net object is dropped, and the map settings state is pushed
 * (param 1) with the list changed */
void CreateGame()
{
    DeleteGameSettings();
    msvc6::MsvcWString playerName = CopyWide(CStateLobbyConnect::WideName());
    S4R_SetPlayerName(playerName); /* the callee takes the string */
    DeleteNetGame();
    game::CGameStateHandler::PushStateInlined(&::game::states::lobby::CStateLobbyMapSettings::Create, 1);
    game::CGameStateHandler::StateListChanged() = 1;
}

/* 0x3E: the net object is made and started when none runs (the start result is not used); the name is passed to 0x4CCC20,
 * its result is ErrorCode() and the sound 0x416 plays with it as the flag. The net object's memory is freed only when its
 * constructor throws (unwind state 2 in the listing) */
void SearchGames()
{
    int unwindState = kUnwindNone;
    void *netMemory = nullptr;
    try {
        if (game::net::CNetGame::Current() == nullptr) {
            netMemory = game_new(kNetGameSize);
            unwindState = kUnwindNetMemory;
            game::net::CNetGame *netGame = MakeNetGame(netMemory);
            unwindState = kUnwindNone; /* set before Start, as the listing does */
            S4R_CNetGame_Start(netGame, false, 0, 0, nullptr);
        }
        msvc6::MsvcString name = CopyNarrow(CStateLobbyConnect::Name());
        const uint32_t code = CallNetNameCode(game::net::CNetGame::Current(), name);
        CStateLobbyConnect::ErrorCode() = code;
        S4R_PlayGuiSound(kSoundNetworkError, (int)code);
    } catch (...) {
        if (unwindState == kUnwindNetMemory)
            util::Free(netMemory);
        throw;
    }
}

} /* namespace */

/* 0x3C: the player's name is set; the net object is made and started when none runs (a failed start shows the error dialog
 * with message 0x962 and returns, keeping the net object). Then the selected session's map is loaded into the settings: when
 * that fails, the settings are made again with the map file of the session. Then the session's name, the mode, the session
 * player count and, for a save, the title of its file (with .exe) are copied into the settings, and sound 0x400 plays. */
void CStateLobbyConnect::JoinSession()
{
    msvc6::MsvcWString playerName = CopyWide(CStateLobbyConnect::WideName());
    S4R_SetPlayerName(playerName); /* the callee takes the string */

    int unwindState = kUnwindNone;
    void *netMemory = nullptr;
    void *settingsMemory = nullptr;
    msvc6::MsvcString title;
    try {
        if (game::net::CNetGame::Current() == nullptr) {
            netMemory = game_new(kNetGameSize);
            unwindState = kUnwindNetMemory;
            game::net::CNetGame *netGame = MakeNetGame(netMemory);
            unwindState = kUnwindNone; /* set before Start, as the listing does */
            if (!S4R_CNetGame_Start(netGame, false, 0, 0, nullptr)) {
                CStateLobbyConnect::ErrorShown() = 1;
                const char *text = resources::CTextManager::Current()->GetText(kTextNetworkStartFailed);
                game::SErrorDialogText::Text()->Assign(text);
                engine::IGuiEngine::Current()->CloseDialog(kDialogConnect);
                engine::IGuiEngine::Current()->OpenDialog(kDialogErrorInfo, MainScreenErrorDialogProc);
                S4R_Trace("GameHost: Unrecoverable network error while starting network for Game Join!");
                return;
            }
        }

        /* bug of the original kept: the index is not checked against SESSION_COUNT */
        msvc6::MsvcString mapName;
        mapName.InitCopy(SelectedSession(*this).mapFile);
        const bool loaded = S4R_CGameSettings_LoadMap(game::CGameSettings::Current(), mapName,
                                                      0,                                             /* human */
                                                      SelectedSession(*this).hostAddress,            /* host address: the session's key */
                                                      1,                                             /* preview */
                                                      1,                                             /* checksums */
                                                      0,                                             /* setup */
                                                      -1,                                            /* AI type */
                                                      -1,                                            /* mode */
                                                      0,                                             /* two players */
                                                      0);                                            /* not two */
        if (!loaded) {
            DeleteGameSettings();
            settingsMemory = game_new(kGameSettingsSize);
            unwindState = kUnwindSettingsMemory;
            game::CGameSettings *created = nullptr;
            if (settingsMemory != nullptr)
                created = S4R_CGameSettings_ctor(static_cast<game::CGameSettings *>(settingsMemory));
            unwindState = kUnwindNone;
            game::CGameSettings::Current() = created;
            game::CGameSettings::Current()->m_mapFile.Assign(SelectedSession(*this).mapFile);
            game::CGameSettings::Current()->m_isSinglePlayer = 0;
        }

        game::CGameSettings *settings = game::CGameSettings::Current();
        settings->m_name.Assign(SelectedSession(*this).name);
        settings->m_gameMode = 2;
        settings->m_campaign = 0;
        settings->m_sessionPlayerCount = (int)SelectedSession(*this).sessionPlayerCount;
        settings->m_isSavegame = SelectedSession(*this).isSavegame;
        if (SelectedSession(*this).isSavegame != 0) {
            msvc6::MsvcString *titleText = S4R_FileTitle(&title, &SelectedSession(*this).file);
            unwindState = kUnwindTitle;
            settings->m_savePath.Assign(*titleText);
            unwindState = kUnwindNone;
            titleText->ReleaseShared();
            AppendExtension(settings->m_savePath);
        }
        S4R_PlayGuiSound(kSoundSessionSelected, CStateLobbyConnect::ScrollTarget());
    } catch (...) {
        if (unwindState == kUnwindNetMemory || unwindState == kUnwindSettingsMemory)
            util::Free(unwindState == kUnwindNetMemory ? netMemory : settingsMemory);
        else if (unwindState == kUnwindTitle)
            title.Free();
        throw;
    }
}

/* 0x72: the error shown flag is cleared, the error dialog closes, this screen opens again, and the back command goes out */
void CStateLobbyConnect::CloseErrorAndReopen()
{
    CStateLobbyConnect::ErrorShown() = 0;
    engine::IGuiEngine::Current()->CloseDialog(kDialogErrorInfo);
    Open();
    SendEvent(kCommandBack);
}

/* 0x4CC4A0 (thiscall, one argument: the event; ret 4; returns al) */
bool CStateLobbyConnect::HandleEvent(const engine::CEvn_Event *event)
{
    switch (event->type) {
    case kMessageKey:
        if (event->wParam == kKeyEscape)
            SendEvent(CStateLobbyConnect::ErrorShown() != 0 ? kCommandCloseError : kCommandBack);
        return true;
    case kCommandBack:
        BackToMultiplayerType();
        return true;
    case kCommandJoin:
        JoinSession();
        return true;
    case kCommandCreate:
        CreateGame();
        return true;
    case kCommandSearch:
        SearchGames();
        return true;
    case kCommandCloseError:
        CloseErrorAndReopen();
        return true;
    default:
        return false;
    }
}

} /* namespace game::states::lobby */

/* hook entry point (original address in the comment); the thiscall takes the state in ECX */
bool CC_THISCALL S4R_CStateLobbyConnect_HandleEvent(::game::states::lobby::CStateLobbyConnect *self, const engine::CEvn_Event *event)
{
    const bool handled = self->CStateLobbyConnect::HandleEvent(event);
    S4R_NO_TAIL_JUMP();
    return handled;
}
