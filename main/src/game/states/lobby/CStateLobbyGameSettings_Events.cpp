/* game/states/lobby/CStateLobbyGameSettings_Events.cpp - 0x4CE550: the event handler of the network game settings screen.
 * The SEH frame of the original (it only releases temporaries) is not reproduced. */
#include "s4.h"
#include "msvc6_crt.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/SJoiningPlayer.hpp"
#include "game/StateList.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/CStateBriefing.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/CStateLobbyMapSettings.hpp"
#include "util/GameHeap.hpp"

namespace {
/* the factories of the queued states (their addresses are the values the list holds) */
constexpr uintptr_t kStateMessageBox = 0x004DC020, kStateAfterMessage = 0x004D4A40, kStateBriefing = 0x004C0EB0,
                    kStateGame = 0x004C4850, kStateLoadGame = 0x004CAB50, kStateLobbyConnect = 0x004CBEF0,
                    kStateLobbyMapSettings = 0x004D18F0;

/* a slot request of 0x57D3B0: the values are not decoded */
struct SSlotRequest {
    int32_t first;
    int32_t kind;
    int32_t value;
};
/* the request of 0x57D3F0 */
struct SSlotRequest2 {
    int32_t first;
    int32_t second;
    int32_t value;
};

/* not rebuilt: the two requests (cdecl) and two methods of this class (0x4CF370 returns al; 0x4CF540), thiscall */
using SendSlotRequestFn = void (CC_CDECL *)(const SSlotRequest *);
using SendSlotRequest2Fn = void (CC_CDECL *)(const SSlotRequest2 *);
using CheckReadyFn = uint8_t (CC_THISCALL *)(void *);
using OnType78Fn = void (CC_THISCALL *)(void *);

void QueueState(uintptr_t factory, int param)
{
    const ::GameState state = {reinterpret_cast<::GameStateFactory>(factory), param};
    ::game::StateList::Instance().PushBack(&state);
}

void SendSlotRequest(int32_t first, int32_t kind, int32_t value)
{
    const SSlotRequest request = {first, kind, value};
    reinterpret_cast<SendSlotRequestFn>(0x0057D3B0)(&request);
}

void SendEvent(unsigned type)
{
    ::engine::CEvn_Event event(type, 0, 0);
    ::engine::IEventEngine::Current()->SendAMessage(event);
}

constexpr int kSlotEmptySeat = 0, kSlotComputerFirst = 2, kSlotComputerSecond = 3, kSlotTypeCount = 4;
}

namespace game::states::lobby {

/* 0x4ce550 (thiscall, one argument; ret 4): vtable slot 2. Returns false for an event it does not handle. */
bool CStateLobbyGameSettings::HandleEvent(const engine::CEvn_Event *ev)
{
    switch (ev->type) {
    case 0x0D: /* wParam: a key */
        if (ev->wParam == 0x1B && GAME_VAR(uint8_t, 0x007B7674) == 0)
            SendEvent(0x4D);
        return true;

    case 0x18: {
        const ::game::CGameSettings *settings = ::game::CGameSettings::Current();
        bool briefing = false;
        if (settings->m_briefingText.len != 0 && ::game::CGameSettings::Current()->m_gameMode == 1) {
            const int mode = CStateLobbyMapSettings::IsMulti();
            if ((mode == 0 || mode == 2) && ::game::CGameSettings::Current()->m_30c != 3)
                briefing = true;
        }
        if (briefing) {
            QueueState(kStateBriefing, 0);
        } else {
            ::engine::IGfxEngine::Current()->SetCursorShape(true, 4);
            ::engine::IGuiEngine::Current()->EnableEventInput(false);
            ::game::states::campaigns::CStateBriefing::SubtitleText().Assign(::game::CGameSettings::Current()->m_subtitle);
            QueueState(kStateGame, 0);
        }
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    }

    case 0x26: { /* wParam: a text */
        wchar_t     wide[0x100];
        const char *text = reinterpret_cast<const char *>(ev->wParam);
        const size_t count = crt_mbstowcs(wide, text, strlen(text));
        wide[count] = L'\0';
        S4R_PlayGuiSound(0x41A, static_cast<int>(reinterpret_cast<uintptr_t>(wide)));
        return true;
    }

    case 0x4D: { /* leave the screen */
        ::game::CGameSettings *settings = ::game::CGameSettings::Current();
        if (settings != nullptr && settings->m_isSavegame != 0 && settings->m_gameMode == 2) {
            ApplyOnDtor() = 0;
            QueueState(kStateLoadGame, 3);
            ::game::CGameStateHandler::StateListChanged() = 1;
        } else {
            ApplyOnDtor() = 0;
            if (m_41c4 != 0) {
                if (settings != nullptr) {
                    QueueState(kStateLobbyMapSettings, settings->m_isSinglePlayer == 0 ? 1 : 0);
                    ::game::CGameStateHandler::StateListChanged() = 1;
                }
            } else {
                S4R_PlayGuiSound(0x419, 0);
                QueueState(kStateLobbyConnect, 1);
                ::game::CGameStateHandler::StateListChanged() = 1;
            }
        }
        if (::game::net::CNetGame *net = ::game::net::CNetGame::Current())
            net->DeletingDestructor(1);
        ::game::net::CNetGame::Current() = nullptr;
        if (::game::CGameSettings *current = ::game::CGameSettings::Current()) {
            current->~CGameSettings();
            game_delete(current);
            ::game::CGameSettings::Current() = nullptr;
        }
        return true;
    }

    case 0x4E:
        if (m_41c4 != 0) {
            ::engine::IGfxEngine::Current()->SetCursorShape(true, 4);
            S4R_RandomizeRaces(this);
            S4R_PlayGuiSound(0x405, 0);
        }
        return true;

    case 0x50:
        if (ev->wParam != 0) {
            ::engine::IGfxEngine::Current()->SetCursorShape(true, 4);
            ::engine::IGuiEngine::Current()->EnableEventInput(false);
        } else {
            ::engine::IGfxEngine::Current()->SetCursorShape(true, 0);
            ::engine::IGuiEngine::Current()->EnableEventInput(true);
        }
        return true;

    case 0x51: {
        const SSlotRequest2 request = {static_cast<int32_t>(ev->wParam), -1, static_cast<int32_t>(ev->lParam)};
        reinterpret_cast<SendSlotRequest2Fn>(0x0057D3F0)(&request);
        return true;
    }

    case 0x52:
        SendSlotRequest(static_cast<int32_t>(ev->lParam), 2, 6 + (ev->wParam != 0 ? 1 : 0));
        return true;
    case 0x53:
        SendSlotRequest(static_cast<int32_t>(ev->lParam), 1, 6 + (ev->wParam != 0 ? 1 : 0));
        return true;
    case 0x54:
        SendSlotRequest(static_cast<int32_t>(ev->lParam), 0, 6 + (ev->wParam != 0 ? 1 : 0));
        return true;
    case 0x55:
        SendSlotRequest(static_cast<int32_t>(ev->lParam), 4, 6 + (ev->wParam != 0 ? 1 : 0));
        return true;

    case 0x56:
        SendSlotRequest(::game::CGameSettings::FindLocalPlayerIndex(), 5, static_cast<int32_t>(ev->wParam));
        return true;

    case 0x57: { /* wParam: a player slot that was clicked */
        const int              slot = static_cast<int>(ev->wParam);
        ::game::CGameSettings *settings = ::game::CGameSettings::Current();
        if (settings->m_isFreeSlot[slot] == 0) {
            /* a taken slot: only the two computer types change places */
            if (settings->m_playerType[slot] == kSlotComputerFirst)
                settings->m_playerType[slot] = kSlotComputerSecond;
            else if (settings->m_playerType[slot] == kSlotComputerSecond)
                settings->m_playerType[slot] = kSlotComputerFirst;
            S4R_CStateLobbyGameSettings_RedrawStep();
            return true;
        }
        const int type = settings->m_playerType[slot];
        if (settings->m_1a0[slot] != 0 || type == kSlotComputerFirst || type == kSlotComputerSecond ||
            (settings->m_gameMode == 2 && settings->m_isRandomRace[slot] != 0)) {
            ++settings->m_playerType[slot];
            settings = ::game::CGameSettings::Current();
            if (settings->m_playerType[slot] == kSlotTypeCount) {
                settings->m_playerType[slot] = settings->m_gameMode != 2 ? kSlotComputerFirst : kSlotEmptySeat;
                settings = ::game::CGameSettings::Current();
            }
            if (settings->m_playerType[slot] == kSlotComputerFirst) {
                /* seat a computer player under its AI name, with no network address */
                ::game::SJoiningPlayer player = {};
                {
                    msvc6::MsvcWString name;
                    ::game::CGameSettings::AIPlayerName(&name, slot);
                    crt_wcscpy(player.name, name.CStr());
                    name.ReleaseShared();
                }
                ::game::CGameSettings::SeatJoiningPlayer(&player, slot);
            } else if (settings->m_playerType[slot] == kSlotEmptySeat) {
                ::game::CGameSettings::ClaimSlot(0, slot);
            }
        }
        LobbyReadyFlag() = reinterpret_cast<CheckReadyFn>(0x004CF370)(this);
        S4R_CStateLobbyGameSettings_RedrawStep();
        return true;
    }

    case 0x58:
        S4R_PlayGuiSound(0x41D, static_cast<int>(ev->wParam));
        return true;

    case 0x78:
        reinterpret_cast<OnType78Fn>(0x004CF540)(this);
        return true;

    case 0xFA1:
        QueueState(kStateMessageBox, 0x9BF);
        QueueState(kStateAfterMessage, 0);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;

    case 0x1F58:
        SendSlotRequest(static_cast<int32_t>(ev->wParam), 9, static_cast<int32_t>(ev->lParam));
        return true;

    default:
        return false;
    }
}

} /* namespace game::states::lobby */

/* 0x4ce550 (hook entry) */
bool CC_THISCALL S4R_CStateLobbyGameSettings_HandleEvent(::game::states::lobby::CStateLobbyGameSettings *self,
                                                        const engine::CEvn_Event *ev)
{
    bool handled = self->::game::states::lobby::CStateLobbyGameSettings::HandleEvent(ev);
    S4R_NO_TAIL_JUMP();
    return handled;
}
