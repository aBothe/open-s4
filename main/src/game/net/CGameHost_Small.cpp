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
#include "game/CPlayerManager.hpp"
#include "config/CConfigManager.hpp"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "util/BoundedCopy.hpp"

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

/* 0x579D60 (handler table slot 0xC0; thiscall, one stack argument that is not read; ret 4; al = 1): the engine's slot 9 (no argument)
 * gives the address; the one-byte message (the local player's number minus one, its low byte) goes there through the engine's slot 8
 * (kind 0xC21, size 1, sendMode 0, flag 1). The original reads the global before slot 9 runs; so does this. The name is a guess. */
bool CGameHost::OnSendLocalPlayerIndex(const void *)
{
    const uint8_t index = static_cast<uint8_t>(game::CPlayerManager::LocalPlayer() - 1);
    const unsigned address = ((unsigned (CC_THISCALL *)(void *))VFUNC(engine, 9))(engine);
    ((void (CC_THISCALL *)(void *, unsigned, int, const void *, int, int, int))VFUNC(engine, 8))(engine, address, 0xC21, &index, 1, 0, 1);
    return true;
}

/* 0x578D10 (handler table slot 0xAC; thiscall, one stack argument: the record; ret 4; al = 1): the record is copied to an 8-byte buffer
 * (the original copies the whole payload length there; a longer packet smashed the stack, so the rebuild copies at most 8 bytes: the
 * payload is 5 bytes). The index is the buffer's first byte and the dword at byte 1 is the value: settings m_258[index] = value (the
 * index is not bounded, as in the original: bug of the original, kept), then RedrawStep. Its meaning: a player's address (see
 * OnSendPlayerAddresses, which sends the same 5 bytes). The name is a guess. */
bool CGameHost::OnSetSlotAddress(const void *record)
{
    uint8_t buffer[8] = {};
    const uint32_t length = ReceivedPayloadLength();
    __builtin_memcpy(buffer, record, length < sizeof(buffer) ? length : sizeof(buffer));
    const uint8_t index = buffer[0];
    uint32_t value = 0;
    __builtin_memcpy(&value, buffer + 1, sizeof(value));
    game::CGameSettings::Current()->m_258[index] = static_cast<int>(value);
    S4R_CStateLobbyGameSettings_RedrawStep();
    return true;
}

/* 0x578F10 (handler table slot 0xB4; thiscall, one stack argument: the record; ret 4; al = 1): the record is copied into a 0x100-byte
 * buffer (at most 0x100 bytes: the original copies the whole payload length, a longer packet overflowed the stack; the rebuild stops
 * at the buffer). The buffer holds the sender's name (wide, at 0) and text (wide, at 0x40). A host sends the buffer to every client
 * (0x40C, all 0x100 bytes, no extra, sendMode 1) before the line is shown: ShowNamedLine(name, text). The bytes past the payload are
 * zero here; the original sent whatever the stack held. The name is a guess. */
bool CGameHost::OnChatLine(const void *record)
{
    uint8_t buffer[0x100] = {};
    const uint32_t length = ReceivedPayloadLength();
    __builtin_memcpy(buffer, record, length < sizeof(buffer) ? length : sizeof(buffer));
    if (isHost != 0)
        SendToEachClient(0x40C, buffer, sizeof(buffer), nullptr, 0, 1);
    S4R_CStateLobbyGameSettings_ShowNamedLine(reinterpret_cast<const wchar_t *>(buffer),
                                              reinterpret_cast<const wchar_t *>(buffer + 0x40));
    return true;
}

/* 0x578D70 (handler table slot 0xF4; thiscall, one stack argument: the text; ret 4; al = 1): see the header. The text is copied
 * first (at most 0xC0 units from byte 0x40), then the name (at most 0x40 units at 0, which can run into the text); the counts
 * are units, so both can leave their field. The buffer is large enough for that; 0x100 bytes of it are sent. In the original a
 * text of more than 95 units runs over the 0x100-byte frame buffer into the SEH frame. */
bool CGameHost::OnSendChatText(const wchar_t *text)
{
    constexpr uint32_t recordSize = 0x100, textOffset = 0x40, textUnits = 0xC0, nameUnits = 0x40;
    uint16_t record[(textOffset + textUnits * sizeof(uint16_t)) / sizeof(uint16_t)] = {};
    util::BoundedCopy::Words(record + textOffset / sizeof(uint16_t), reinterpret_cast<const uint16_t *>(text), textUnits);
    {
        msvc6::MsvcWString name;
        config::CConfigManager::CopyPlayerName(&name);
        msvc6::UnwindGuard nameGuard([&name] { name.ReleaseShared(); });
        util::BoundedCopy::Words(record, reinterpret_cast<const uint16_t *>(name.CStr()), nameUnits);
    }
    if (isHost != 0) {
        SendToEachClient(0x40C, record, recordSize, nullptr, 0, 1);
        msvc6::MsvcWString name;
        config::CConfigManager::CopyPlayerName(&name);
        msvc6::UnwindGuard nameGuard([&name] { name.ReleaseShared(); });
        S4R_CStateLobbyGameSettings_ShowNamedLine(name.CStr(), text);
    } else {
        SendToHostAddress(0x40C, record, recordSize, nullptr, 0, 1);
    }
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

bool CC_THISCALL S4R_CGameHost_OnSendLocalPlayerIndex(CGameHost *self, const void *arg)
{
    const bool result = self->OnSendLocalPlayerIndex(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnSetSlotAddress(CGameHost *self, const void *record)
{
    const bool result = self->OnSetSlotAddress(record);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnChatLine(CGameHost *self, const void *record)
{
    const bool result = self->OnChatLine(record);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnSendChatText(CGameHost *self, const wchar_t *text)
{
    const bool result = self->OnSendChatText(text);
    S4R_NO_TAIL_JUMP();
    return result;
}
