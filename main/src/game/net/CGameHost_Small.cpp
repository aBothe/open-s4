/**
 * @file CGameHost_Small.cpp
 * @brief Small message handlers of CGameHost (entries of the handler table that InstallHandlerTable writes)
 * @details
 *   CGameHost: 0x577E60, 0x5770A0, 0x57ACD0, 0x57AD40, 0x57B380, 0x57A710 and 0x57AAB0. Each takes one stack
 *   argument (ret 4) and returns al = 1 (true), except the sync reports, which return true on every path as well.
 *   Not exercised in a test: they need a multiplayer game.
 */
#include "s4.h"
#include "Win32Imports.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/CGameSettings.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"

using engine::CEvn_Event;
using game::net::CGameHost;

/* 0x577E60 (handler; thiscall, one stack argument (not read); ret 4; al = 1): for every slot below m_playerCount, a 0x40A
 * message goes to every client through SendToEachClient: the slot index byte, then m_258 of the slot as a dword (5 bytes).
 * The lobby stamp (+0x20) is set to the time after the loop. The name is a guess. */
bool CGameHost::OnSendPlayerAddresses(const void *)
{
    for (int i = 0; i < game::CGameSettings::Current()->m_playerCount; ++i) {
        uint8_t message[5];
        const uint32_t slotValue = static_cast<uint32_t>(game::CGameSettings::Current()->m_258[i]);
        message[0] = static_cast<uint8_t>(i);
        __builtin_memcpy(message + 1, &slotValue, sizeof(slotValue));
        SendToEachClient(0x40A, message, sizeof(message), NULL, 0, 1);
    }
    lobbyStamp20 = winapi::winmm::timeGetTime();
    return true;
}

/* 0x5770A0 (handler; thiscall, one stack argument: the address, 0 for all; ret 4; al = 1): the host search is traced. The word
 * 0x3E8 goes to the address (-1 for 0) through the engine's slot 8 (kind 0xC21, sendMode 0, flag 1), then ExpireListB. The name is a guess. */
bool CGameHost::OnStartHostSearch(uint32_t address)
{
    S4R_Trace("Start searching Host .... ");
    const uint16_t kind = 0x3E8;
    const unsigned to = (address != 0) ? static_cast<unsigned>(address) : 0xFFFFFFFFu;
    ((void (CC_THISCALL *)(void *, unsigned, int, const void *, int, int, int))VFUNC(engine, 8))(engine, to, 0xC21, &kind, 2, 0, 1);
    ExpireListB();
    return true;
}

/* 0x57ACD0 (handler; thiscall, one stack argument: a 5-byte record; ret 4; al = 1): the record's tick (dword at 0) goes to
 * SetStateAt with the player (bits 4..7 of byte 4) and the state (bits 0..3 of byte 4). Then syncSum[player] gets tick - Tick2()
 * and syncSamples[player] goes up by one. The name is a guess. */
bool CGameHost::OnSyncReportA(const uint8_t *record)
{
    uint32_t tick;
    __builtin_memcpy(&tick, record, sizeof(tick));
    const uint32_t state = record[4] & 0xFu;
    const uint32_t player = (record[4] >> 4) & 0xFu;
    stacks->SetStateAt(static_cast<int32_t>(tick), player, state);
    const int32_t delta = static_cast<int32_t>(tick) - Tick2();
    syncSum[player] += delta;
    syncSamples[player] += 1;
    return true;
}

/* 0x57AD40 (handler; thiscall, one stack argument: a 5-byte record; ret 4; al = 1): the record's tick (dword at 0) and byte 4
 * (the player, 1 based; the slot is byte 4 - 1). When HasStateAt(tick, slot) holds nothing else happens. Else SetStateAt(tick, slot, 0),
 * syncSum[slot] gets tick - Tick2() and syncSamples[slot] goes up by one. The name is a guess. */
bool CGameHost::OnSyncReportB(const uint8_t *record)
{
    uint32_t tick;
    __builtin_memcpy(&tick, record, sizeof(tick));
    const int slot = static_cast<int>(record[4]) - 1;
    const uint8_t player = static_cast<uint8_t>(slot);
    if (stacks->HasStateAt(static_cast<int32_t>(tick), player))
        return true;
    stacks->SetStateAt(static_cast<int32_t>(tick), player, 0);
    const int32_t delta = static_cast<int32_t>(tick) - Tick2();
    syncSum[slot] += delta;
    syncSamples[slot] += 1;
    return true;
}

/* 0x57B380 (handler; thiscall, one stack argument: the slot; ret 4; al = 1): the address of the slot (m_address) is forgotten by the
 * engine (slot 13), its claim is removed (ClaimSlot with -1), the client list removes it, m_isFreeSlot of the slot becomes 1, the
 * word 0x41D goes to the address through the engine's slot 8 (kind 0xC21, sendMode 0, flag 1), then RedrawStep. The name is a guess. */
bool CGameHost::OnRemoveSlot(uint32_t slot)
{
    const uint32_t address = static_cast<uint32_t>(game::CGameSettings::Current()->m_address[slot]);
    ((void (CC_THISCALL *)(void *, unsigned))VFUNC(engine, 13))(engine, address);
    S4R_CGameSettings_ClaimSlot(static_cast<int32_t>(address), -1);
    clients->Remove(address);
    game::CGameSettings::Current()->m_isFreeSlot[slot] = 1;
    const uint16_t kind = 0x41D;
    ((void (CC_THISCALL *)(void *, unsigned, int, const void *, int, int, int))VFUNC(engine, 8))(engine, address, 0xC21, &kind, 2, 0, 1);
    S4R_CStateLobbyGameSettings_RedrawStep();
    return true;
}

/* the body of 0x57A710 and 0x57AAB0: the engine's slot 14 (no argument), then an event 0x19 (CEvn_Event(0x19, 0, 0), as SendTickEvent
 * builds it) goes to the event engine through SendAMessage. The name is a guess. */
void CGameHost::EngineEventAfterSlot14()
{
    ((void (CC_THISCALL *)(void *))VFUNC(engine, 14))(engine);
    CEvn_Event ev(0x19u, 0u, 0u);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x57A710 (handler; thiscall, one stack argument (not read); ret 4; al = 1): EngineEventAfterSlot14 */
bool CGameHost::OnEngineEventA(const void *)
{
    EngineEventAfterSlot14();
    return true;
}

/* 0x57AAB0 (handler; thiscall, one stack argument (not read); ret 4; al = 1): the same body as OnEngineEventA */
bool CGameHost::OnEngineEventB(const void *)
{
    EngineEventAfterSlot14();
    return true;
}

/* the hook entries of the handlers above (thiscall, ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSendPlayerAddresses(CGameHost *self, const void *arg)
{
    const bool result = self->OnSendPlayerAddresses(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnStartHostSearch(CGameHost *self, uint32_t address)
{
    const bool result = self->OnStartHostSearch(address);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnSyncReportA(CGameHost *self, const uint8_t *record)
{
    const bool result = self->OnSyncReportA(record);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnSyncReportB(CGameHost *self, const uint8_t *record)
{
    const bool result = self->OnSyncReportB(record);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnRemoveSlot(CGameHost *self, uint32_t slot)
{
    const bool result = self->OnRemoveSlot(slot);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnEngineEventA(CGameHost *self, const void *arg)
{
    const bool result = self->OnEngineEventA(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnEngineEventB(CGameHost *self, const void *arg)
{
    const bool result = self->OnEngineEventB(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}
