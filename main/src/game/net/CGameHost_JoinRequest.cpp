/**
 * @file CGameHost_JoinRequest.cpp
 * @brief CGameHost::OnJoinRequest (handler table slot 0x9C): a client's join record (kind 0x3F5) is checked, seated and listed
 * @details
 *   0x577AD0 (thiscall, one stack argument: the payload pointer; ret 4; al = 1 on every path). The payload is copied
 *   (ReceivedPayloadLength bytes, SJoinRecord) and the sender is the engine's address (engine slot 9, no argument).
 *   - When the sender is already in the client list, nothing else happens.
 *   - The record's engine address (+0x41) becomes the engine's address again (slot 9).
 *   - When one of the five version dwords differs from the globals, the reply 0x418 goes to the engine's address and
 *     nothing else happens.
 *   - The seat: a loaded save (m_isSavegame) seats by the slot byte at +0x63 of the record; else, with m_4a7 set, the
 *     slot is the index of the record's address among the settings' addresses (none: refused); else the slot is -1.
 *     A seated player gets the reply 0x401 to the sender's address, and the sender is added to the client list (0x572ED0)
 *     with a trace, when the list does not have it yet. A refused player gets the reply 0x40E to the engine's address.
 *   - Then the seated player's free-slot flag is cleared (m_isFreeSlot of the first session player with the sender's
 *     address), RedrawStep runs and the event 0x40B goes to sendTarget (S4R_ListForward, with 0).
 *   The reply words and their names are guesses. Not exercised by a test: it needs a multiplayer join.
 */
#include "s4.h"
#include "msvc6.h"
#include "CInputProcessor.hpp"
#include "game/CGameSettings.hpp"
#include "game/SJoiningPlayer.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CSimpleNet.hpp"
#include "game/net/SJoinRecord.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "util/SAppGlobals.hpp"

using game::net::CGameHost;
using game::net::SJoinRecord;

namespace {

/* the reply kinds of this handler (guesses from their use): accepted, seat refused, version mismatch */
constexpr uint16_t kReplyAccepted = 0x401;
constexpr uint16_t kReplySeatRefused = 0x40E;
constexpr uint16_t kReplyVersionMismatch = 0x418;
/* the kind of the event that goes to sendTarget once the join is handled (a guess) */
constexpr uint32_t kEventJoinHandled = 0x40B;
/* the packet id of every reply (the same id as the other sends of the host) */
constexpr uint32_t kReplyPacketId = 0xC21;
/* the slot byte of the record (the last byte of SJoinRecord) that a loaded save reads as the slot */
constexpr uint32_t kSlotRequestOffset = 0x63;

/* engine slot 9 (0x24), thiscall, no argument: the address the engine reports for this side of the session (the name is a guess) */
uint32_t EngineAddress(void *engine)
{
    return reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(engine, 9))(engine);
}

/* engine slot 8 (CallSendPacket): the two-byte reply goes to the address with the packet id, sendMode 1, flag 1 */
void SendReply(void *engine, uint32_t address, uint16_t kind)
{
    static_cast<game::net::CSimpleNet *>(engine)->CallSendPacket(address, kReplyPacketId, &kind, sizeof(kind), 1, 1);
}

/* 0x572ED0 (thiscall on the client list, two stack arguments: the address, the index; callee cleans) */
void AddClientToList(void *clients, uint32_t address, uint32_t index)
{
    static_cast<game::net::CClientList *>(clients)->AddClient(address, index);
}

} // namespace

/* 0x577AD0 (thiscall, one stack argument: the payload pointer; ret 4; al = 1). See the header of this file. */
bool CGameHost::OnJoinRequest(const void *payload)
{
    /* the original copies the whole payload into its frame; SJoinRecord is the largest part that is read (up to +0x63) */
    SJoinRecord record = {};
    const uint32_t payloadLength = ReceivedPayloadLength() & 0xFFFFu;
    __builtin_memcpy(&record, payload, payloadLength < sizeof(record) ? payloadLength : sizeof(record));

    const uint32_t senderAddress = EngineAddress(engine);
    if (clients->ContainsAddress(senderAddress))
        return true;

    record.engineAddress = EngineAddress(engine);

    game::CGameSettings *const settings = game::CGameSettings::Current();
    const game::SJoiningPlayer *const joining = reinterpret_cast<const game::SJoiningPlayer *>(&record);

    const bool versionsMatch =
        record.version0 == util::SAppGlobals::FileVersionMS() && record.version1 == util::SAppGlobals::FileVersionLS() &&
        record.version2 == static_cast<uint32_t>(util::SAppGlobals::DisplayValue0()) &&
        record.version3 == static_cast<uint32_t>(util::SAppGlobals::DisplayValue1()) &&
        record.version4 == static_cast<uint32_t>(util::SAppGlobals::DisplayValue2());
    if (!versionsMatch) {
        SendReply(engine, EngineAddress(engine), kReplyVersionMismatch);
        return true;
    }

    /* not part of the original: a host on two networks tells the client its address on the client's network. The settings
       already hold the old address. */
    const uint32_t previousAddress = static_cast<game::net::CSimpleNet *>(engine)->UseLocalAddressTowards(senderAddress);
    if (previousAddress != 0) {
        const int address = static_cast<int>(static_cast<game::net::CSimpleNet *>(engine)->CallReturnDword10());
        if (settings->m_hostAddress == static_cast<int>(previousAddress))
            settings->m_hostAddress = address;
        for (unsigned i = 0; i < 9; ++i) {
            if (settings->m_address[i] == static_cast<int>(previousAddress))
                settings->m_address[i] = address;
        }
    }

    bool seated = false;
    if (settings->m_isSavegame != 0) {
        const int32_t slotRequest = static_cast<int8_t>(reinterpret_cast<const uint8_t *>(&record)[kSlotRequestOffset]);
        seated = game::CGameSettings::SeatJoiningPlayer(joining, slotRequest);
    } else if (settings->m_4a7 != 0) {
        int32_t settingsIndex = -1;
        for (int32_t i = 0; i < 8; ++i) {
            if (settings->m_address[i] == static_cast<int32_t>(record.engineAddress)) {
                settingsIndex = i;
                break;
            }
        }
        seated = settingsIndex >= 0 && game::CGameSettings::SeatJoiningPlayer(joining, settingsIndex);
    } else {
        seated = game::CGameSettings::SeatJoiningPlayer(joining, -1);
    }

    if (!seated) {
        SendReply(engine, EngineAddress(engine), kReplySeatRefused);
        return true;
    }

    SendReply(engine, senderAddress, kReplyAccepted);
    if (!clients->ContainsAddress(senderAddress)) {
        const int32_t clientIndex = clients->Count();
        AddClientToList(clients, senderAddress, static_cast<uint32_t>(clientIndex));
        S4R_Trace("Add Client #%d with IP %d.%d.%d.%d to ClientList", clientIndex,
                  static_cast<int>(senderAddress & 0xFFu), static_cast<int>((senderAddress >> 8) & 0xFFu),
                  static_cast<int>((senderAddress >> 16) & 0xFFu), static_cast<int>((senderAddress >> 24) & 0xFFu));
    }

    /* the first session player whose address is the sender's loses its free-slot flag */
    const uint32_t sessionPlayerCount = static_cast<uint32_t>(settings->m_sessionPlayerCount);
    int32_t freeSlot = -1;
    for (uint32_t i = 0; i < sessionPlayerCount; ++i) {
        if (freeSlot == -1 && settings->m_address[i] == static_cast<int32_t>(senderAddress))
            freeSlot = static_cast<int32_t>(i);
    }
    if (freeSlot >= 0)
        settings->m_isFreeSlot[freeSlot] = 0;

    game::states::lobby::CStateLobbyGameSettings::RedrawStep();
    S4R_ListForward(sendTarget, kEventJoinHandled, 0u);
    return true;
}

/* the hook entry of 0x577AD0 (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CGameHost_OnJoinRequest(game::net::CGameHost *self, const void *payload)
{
    const bool result = self->OnJoinRequest(payload);
    S4R_NO_TAIL_JUMP();
    return result;
}
