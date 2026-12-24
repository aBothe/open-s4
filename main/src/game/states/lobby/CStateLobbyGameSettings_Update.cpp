/* game/states/lobby/CStateLobbyGameSettings_Update.cpp - 0x4CDB60: vtable slot 3 of the network game settings screen: copies
 * CGameSettings into the eight player slots and into the static summary record (0x7B7618).
 * The SEH frame of the original (it only releases temporary strings) is not reproduced. */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/SLobbyPlayerSlot.hpp"

namespace {
/* not rebuilt: the player's name (0x4F00C0, thiscall on the settings, the result and the player; ret 8), 0x4CF370 (thiscall,
   returns al) and the GUI refresh 0x5394C0 (cdecl) */
using SettingsPlayerNameFn = msvc6::MsvcWString *(CC_THISCALL *)(::game::CGameSettings *, msvc6::MsvcWString *, int);
using CheckReadyFn = uint8_t (CC_THISCALL *)(void *);
using RefreshGuiFn = void (CC_CDECL *)(void);

constexpr uint32_t kLoopbackAddress = 0x0100007F;
constexpr int      kPlayerCount = 8, kNoValue = 6;
}

namespace game::states::lobby {

/* 0x4cdb60 (thiscall, one stack argument; ret 4) */
void CStateLobbyGameSettings::Update(bool refreshGui)
{
    ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    if (settings == nullptr)
        return;
    int own = -1;
    if (settings->m_4a7 != 0) {
        /* the first player whose address is local */
        for (int i = 0; i < kPlayerCount; i++) {
            ::game::net::CNetGame *const net = ::game::net::CNetGame::Current();
            const uint32_t address = static_cast<uint32_t>(::game::CGameSettings::Current()->m_address[i]);
            const bool     local = net->flag0C != 0 ? net->host->IsLocalAddress(address) : address == kLoopbackAddress;
            if (local) {
                own = i;
                break;
            }
        }
    } else {
        own = ::game::CGameSettings::FindLocalPlayerIndex();
    }

    ::game::CGameSettings::Current()->m_254 = 0;
    bool anyValue = false;
    for (int i = 0; i < ::game::CGameSettings::Current()->m_playerCount; i++) {
        if (::game::CGameSettings::Current()->m_1ac[i] != kNoValue)
            anyValue = true;
    }

    for (int i = 0; i < ::game::CGameSettings::Current()->m_playerCount; i++) {
        SLobbyPlayerSlot &slot = reinterpret_cast<SLobbyPlayerSlot *>(&m_records[0])[i];
        const uint8_t     closed = ::game::CGameSettings::Current()->m_1a0[i];
        slot.closed = closed;
        if (closed == 0)
            ++::game::CGameSettings::Current()->m_254;
        {
            msvc6::MsvcWString name;
            reinterpret_cast<SettingsPlayerNameFn>(0x004F00C0)(::game::CGameSettings::Current(), &name, i);
            msvc6::UnwindGuard freeName([&] { name.ReleaseShared(); });
            slot.name.Assign(name);
        }
        slot.startSlot = ::game::CGameSettings::Current()->m_slot[i];
        settings = ::game::CGameSettings::Current();
        if (settings->m_playerType[i] != 1) {
            slot.state28 = 0;
        } else {
            const uint32_t value = static_cast<uint32_t>(settings->m_258[i]);
            if (value < GAME_VAR(uint32_t, 0x00A31B00))
                slot.state28 = 0;
            else
                slot.state28 = value < GAME_VAR(uint32_t, 0x00A31BF0) ? 1 : 2;
        }
        slot.playerType = ::game::CGameSettings::Current()->m_playerType[i];
        if (anyValue)
            slot.race = ::game::CGameSettings::Current()->m_race[i];
        slot.value24 = ::game::CGameSettings::Current()->m_1d0[i];
        slot.value2C = ::game::CGameSettings::Current()->m_1ac[i];
        slot.team = ::game::CGameSettings::Current()->m_team[i];
        slot.isLocal = 0;
        settings = ::game::CGameSettings::Current();
        if (settings->m_isSavegame != 0) {
            slot.isFreeSlot = settings->m_4a6 != 0 ? settings->m_isFreeSlot[i] : 0;
        } else if (settings->m_isFreeSlot[i] != 0) {
            slot.isFreeSlot = 1;
        } else {
            const int type = settings->m_playerType[i];
            slot.isFreeSlot = type == 2 || type == 3;
        }
        const int logo = ::game::CGameSettings::Current()->m_158[i];
        if (slot.logo != logo) {
            slot.logo = logo;
            m_dirty[i] = 1;
        }
        if (i == own)
            ApplyOnDtor() = slot.value2C == kNoValue;
    }

    settings = ::game::CGameSettings::Current();
    Record &summary = SummaryRecord();
    if (own != -1) {
        summary.m_084 = settings->m_slot[own];
        summary.m_090 = settings->m_158[own];
        summary.m_088 = settings->m_race[own];
        summary.m_08c = settings->m_team[own];
        if (m_41c4 != 0) {
            reinterpret_cast<SLobbyPlayerSlot *>(&m_records[0])[own].isLocal = 1;
            settings = ::game::CGameSettings::Current();
        }
        summary.m_058 = settings->m_isRandomRace[own] == 0;
    }
    summary.m_048 = settings->m_254;
    summary.m_054 = settings->m_mapSize;
    {
        msvc6::MsvcString address;
        ::game::net::CNetGame::Current()->AddressText(&address, static_cast<uint32_t>(settings->m_hostAddress));
        msvc6::UnwindGuard freeAddress([&] { address.ReleaseShared(); });
        summary.m_text24.Assign(address);
    }
    settings = ::game::CGameSettings::Current();
    summary.m_04c = settings->m_sessionPlayerCount;
    summary.m_095 = settings->m_4ad;
    summary.m_059 = settings->m_317 == 0;
    summary.m_list = &m_records[0];
    summary.m_name.Assign(settings->m_name);
    summary.m_text34.Assign("Conflict Mode");
    settings = ::game::CGameSettings::Current();
    summary.m_05d = settings->m_218;
    for (int i = 0; i < kPlayerCount; i++) {
        summary.m_logos[i] = settings->m_158[i];
        if (own == i)
            summary.m_ownLogo = settings->m_158[i];
    }
    if (m_41c4 != 0) {
        const uint8_t ready = reinterpret_cast<CheckReadyFn>(0x004CF370)(this);
        settings = ::game::CGameSettings::Current();
        LobbyReadyFlag() = ready;
    }
    summary.m_0aa = settings->m_1ac[own] == kNoValue;
    CodeStep();

    if (!refreshGui)
        return;
    reinterpret_cast<RefreshGuiFn>(0x005394C0)();
    if (::engine::IGfxEngine::Current()->GetCursorShape() == 4 && summary.m_05c != 0) {
        const int local = ::game::CGameSettings::FindLocalPlayerIndex();
        if (::game::CGameSettings::Current()->m_1ac[local] == 0)
            ::engine::IGfxEngine::Current()->SetCursorShape(true, 0);
    }
}

} /* namespace game::states::lobby */

/* 0x4cdb60 (hook entry) */
void CC_THISCALL S4R_CStateLobbyGameSettings_Update(::game::states::lobby::CStateLobbyGameSettings *self, bool refreshGui)
{
    self->Update(refreshGui);
    S4R_NO_TAIL_JUMP();
}
