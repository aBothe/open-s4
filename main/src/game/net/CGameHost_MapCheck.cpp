/* game/net/CGameHost_MapCheck.cpp - two handlers of the session's handler table (CGameHost::InstallHandlerTable). The names are
   guesses from their bodies.
   - CGameHost::OnMapCheckRecord (0x577260, table entry 0x98): a 0x160-byte message is turned into a record of 0x169 bytes (the
     sender's address, the CheckMap result for the map named in the message, a time stamp, then the message) that goes to QueueListB.
   - CGameHost::OnSettingsRecord (0x578220, table entry 0xA8): the message's first ReceivedPayloadLength() bytes are a lobby record for
     ApplyLobbyRecord. Then the map of the settings is checked, and when it is missing the host is asked for it and the download is
     scheduled (see the member's comment).
   Not reproduced: the listing's uninitialised stack bytes (the allocator byte of the name string is never read here), and a message
   name without a terminating zero: the rebuilt scan stops at the end of the message, the original reads on into the frame. */
#include "msvc6.h"
#include "util/Traces.hpp"
#include "UnwindGuard.hpp"
#include "Win32Imports.h"
#include "engine/IEventEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CSimpleNet.hpp"
#include "msvc6_runtime.hpp"
#include "msvc6_string.h"

namespace {

/* the message of 0x577260: the handler does nothing for any other length */
constexpr uint16_t kMapCheckMessageSize = 0x160;
/* the record that QueueListB takes: the key (the sender), the check result, the stamp, then the message after nine bytes */
constexpr uint32_t kRecordKeyOffset     = 0x00;
constexpr uint32_t kRecordCheckOffset   = 0x04;
constexpr uint32_t kRecordStampOffset   = 0x05;
constexpr uint32_t kRecordMessageOffset = 0x09;
constexpr uint32_t kRecordSize          = kRecordMessageOffset + kMapCheckMessageSize;
/* inside the message: the map name (a C string) and the map checksum (a dword) */
constexpr uint32_t kMessageNameOffset     = 0x40;
constexpr uint32_t kMessageChecksumOffset = 0x140;
/* the lobby record of 0x578220 (the same size as the copy in CGameHost_Lobby.cpp) */
constexpr uint32_t kLobbyRecordSize = 0x78;
/* one block of the map file (the same value as CGameHost_MapBlocks.cpp) */
constexpr uint32_t kMapBlockSize = 0x300;
/* the kind of the map request that 0x578220 sends to the host */
constexpr int32_t kMapRequestKind = 0x412;
/* the event that starts the transfer, with wParam 1 */
constexpr unsigned kTransferEventType = 0x50u;

} /* namespace */

/* 0x577260 (handler table entry 0x98; thiscall, one stack argument: the message; ret 4; al = 1). A message whose length is not 0x160
   is ignored. Else the record is built: the sender's address (engine slot 9, CSimpleNet::ReturnDword17C), the message at +9, then
   CheckMap of the settings with the map name (message +0x40, a C string) and the checksum (message +0x140, a dword) gives the byte +4,
   and timeGetTime the stamp at +5. QueueListB takes the record. */
bool game::net::CGameHost::OnMapCheckRecord(const void *message)
{
    if (static_cast<uint16_t>(ReceivedPayloadLength()) != kMapCheckMessageSize)
        return true;

    uint8_t record[kRecordSize] = {};
    const uint32_t sender       = static_cast<CSimpleNet *>(engine)->ReturnDword17C();
    __builtin_memcpy(record + kRecordKeyOffset, &sender, sizeof(sender));

    /* the original copies the length it reads again here, which is 0x160 as tested above; a longer one is cut to the record */
    const uint16_t length = static_cast<uint16_t>(ReceivedPayloadLength());
    __builtin_memcpy(record + kRecordMessageOffset, message, length < kMapCheckMessageSize ? length : kMapCheckMessageSize);

    /* the name: a copy of the C string at +0x40 of the message, up to its zero (the scan stops at the end of the message) */
    const uint8_t *const nameStart  = record + kRecordMessageOffset + kMessageNameOffset;
    const uint8_t *const messageEnd = record + kRecordMessageOffset + kMapCheckMessageSize;
    uint32_t             nameLength = 0;
    while (nameStart + nameLength < messageEnd && nameStart[nameLength] != 0)
        ++nameLength;
    msvc6::MsvcString name = {};
    name.Assign(reinterpret_cast<const char *>(nameStart), nameLength);
    msvc6::UnwindGuard releaseName([&name] { name.ReleaseShared(); });

    int32_t checksum = 0;
    __builtin_memcpy(&checksum, record + kRecordMessageOffset + kMessageChecksumOffset, sizeof(checksum));
    const uint8_t mapChecked = game::CGameSettings::Current()->CheckMap(name, checksum) ? 1u : 0u;
    record[kRecordCheckOffset] = mapChecked;

    releaseName.Dismiss();
    name.ReleaseShared();

    const uint32_t stamp = winapi::winmm::timeGetTime();
    __builtin_memcpy(record + kRecordStampOffset, &stamp, sizeof(stamp));
    QueueListB(record);
    return true;
}

/* 0x578220 (handler table entry 0xA8; thiscall, one stack argument: the message; ret 4; al = 1). The message's first
   ReceivedPayloadLength() bytes are copied to a lobby record (0x78 bytes; bug of the original fixed: its copy had no bound
   check) and ApplyLobbyRecord takes it. Then, when the flag +0x4D is clear:
   - the map of the settings passes CheckMap (m_mapFile, m_mapChecksum), or a save is loaded (m_isSavegame), or a map request is
     pending (+0x4C): the flag is set and nothing else happens;
   - else the host gets the map request (kind 0x412, no data), the event 0x50 (wParam 1) goes to the event engine, the block count is
     ceil(m_mapFileSize / 0x300), the block flags (+0x48) are allocated and cleared, the map buffer (+0x44) is allocated, the stamp
     of the count (+0x50) is cleared and the request is marked (+0x4C), and the download trace is written.
   The flag +0x4D is set on every path that gets this far. The name is a guess. */
bool game::net::CGameHost::OnSettingsRecord(const void *message)
{
    uint8_t lobbyRecord[kLobbyRecordSize];
    const uint16_t length = static_cast<uint16_t>(ReceivedPayloadLength());
    __builtin_memcpy(lobbyRecord, message, length < sizeof(lobbyRecord) ? length : sizeof(lobbyRecord));
    ApplyLobbyRecord(reinterpret_cast<const SLobbyRecord *>(lobbyRecord));

    if (unk4D != 0)
        return true;

    game::CGameSettings *const settings = game::CGameSettings::Current();
    if (settings->CheckMap(settings->m_mapFile, settings->m_mapChecksum) || settings->m_isSavegame != 0 || unk4C != 0) {
        unk4D = 1;
        return true;
    }

    SendToHostAddress(kMapRequestKind, nullptr, 0u, nullptr, 0u, 1u);
    engine::CEvn_Event transferEvent(kTransferEventType, 1u, 0u);
    engine::IEventEngine::Current()->SendAMessage(transferEvent);

    const uint32_t size   = static_cast<uint32_t>(settings->m_mapFileSize);
    const uint32_t blocks = size / kMapBlockSize + (size % kMapBlockSize != 0 ? 1u : 0u);
    unk54                 = blocks;
    unk48                 = msvc6::OperatorNew(blocks);
    __builtin_memset(unk48, 0, blocks);
    unk44 = msvc6::OperatorNew(size);
    unk50 = 0;
    unk4C = 1;
    S4R_Trace("GameHost.cpp: Map download scheduled. Waiting for %d bytes in %d blocks.!", static_cast<int>(size),
              static_cast<int>(blocks));
    unk4D = 1;
    return true;
}

/* the thunks of the two handlers (the original's entry points; see the header) */
bool CC_THISCALL S4R_CGameHost_OnMapCheckRecord(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnMapCheckRecord(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnSettingsRecord(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnSettingsRecord(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}
