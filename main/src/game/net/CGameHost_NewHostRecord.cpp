/**
 * @file CGameHost_NewHostRecord.cpp
 * @brief CGameHost::OnNewHostRecord (handler table key 0xA0): a list-B record is taken as the new host
 * @details
 *   0x577540 (thiscall, one stack argument: the index of a node of the second list; ret 4; al = 1 on every path). The name is
 *   a guess from the trace "GameHost.cpp: Got new Host %s".
 *   - The node is the index-th node of the second list. When the list is shorter the sentinel is taken, and its block is
 *     read as the original does (the port does not check for the sentinel either).
 *   - The record's dwords at +0x152, +0x14D and +0x164 go to the game settings (session player count, map file size, +0x298).
 *   - The message SHostAnnounceMessage (kind 0x3FF, 0x66 bytes) is built: the local player's name, this machine's address,
 *     the five version globals, and bytes of the record and the settings. Its last byte is the probe's byte +0x83C, which
 *     is read after S4R_CheckSaveFileAddOns; the bool that call returns is not used by the original, nor here.
 *   - The title of the record's name, with ".exe" added, goes to the file manager (its slot 13) before the check, so the
 *     file manager sees the title with the extension. The original appends ".exe" before that call; the port does the same.
 *   - The client list loses its first client while the list holds a whole client (EraseAt(0)); then the record's key is
 *     added as a client (AddClient(key, 0)), the message goes to the address of the first client (engine slot 8: packet
 *     0xC21, sendMode 1, flag 1), that address is traced through the engine's text (slot 11), and the lobby request stamp
 *     becomes timeGetTime().
 *   The probe is a CGameChunkGeneral (0x858 bytes) whose vtable is set here; the rest is filled by the check.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "Win32Imports.h"
#include "config/CConfigManager.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CSimpleNet.hpp"
#include "game/net/SHostAnnounceMessage.hpp"
#include "game/savegame/CGameChunkGeneral.hpp"
#include "game/savegame/SaveFileAddOnsCheck.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "util/SAppGlobals.hpp"

using game::net::CGameHost;
using game::net::SHostAnnounceMessage;

namespace {

/* the message kind of the announcement (0x3FF) and the packet id of the send (the same id as the other sends of the host) */
constexpr uint16_t kNewHostMessageKind = 0x3FF;
constexpr uint32_t kHostPacketId = 0xC21;
/* the name units copied into the message (wcsncpy count; the unit after them is zero) */
constexpr unsigned kNameUnits = 31;
/* the vtable of CGameChunkGeneral (0x5D91B0): the probe's first dword */
const uintptr_t kChunkGeneralVtable = EXE_ADDRESS(0x005D91B0);

/* offsets in the list-B record (the record starts at the node's key, +8 of the node) */
constexpr uint32_t kRecordNameOffset = 0x49;                 /* C string of the map or game name */
constexpr uint32_t kRecordByteNeedsTestOffset = 0x163;       /* byte: 0 = no record test */
constexpr uint32_t kRecordValueOffset = 0x15F;               /* int: compared with the probe's result */
constexpr uint32_t kRecordSessionPlayerCountOffset = 0x152;  /* dword: the game settings' m_sessionPlayerCount (+0x58) */
constexpr uint32_t kRecordMapFileSizeOffset = 0x14D;         /* dword: the game settings' m_mapFileSize (+0x304) */
constexpr uint32_t kRecordSettingsValueOffset = 0x164;       /* dword: the game settings' +0x298 (name is a guess) */
constexpr uint32_t kRecordDword15BOffset = 0x15B;            /* dword: copied into the message (name not known) */

uint32_t ReadRecordDword(const uint8_t *record, uint32_t offset)
{
    return *reinterpret_cast<const uint32_t *>(record + offset);
}

/* the list holds a whole client (0x20 bytes) when it has a first client and its byte size has a bit at 0x20 or above (the
   original's test of the byte size: `test edx, 0xFFFFFFE0`) */
bool ClientListHoldsWholeClient(const game::net::CClientList *clients)
{
    if (clients->first == nullptr)
        return false;
    const uint32_t byteSize = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(clients->last) -
                                                    reinterpret_cast<uintptr_t>(clients->first));
    return (byteSize & 0xFFFFFFE0u) != 0;
}

} // namespace

/* 0x577540 (thiscall, one stack argument: the index of a list-B node; ret 4; al = 1). See the file header. */
bool CGameHost::OnNewHostRecord(uint32_t index)
{
    /* the index-th node; the walk stops at the sentinel when the list is shorter (the sentinel is not tested afterwards) */
    ListBNode *const sentinel = static_cast<ListBNode *>(listBHead);
    ListBNode *node = sentinel->next;
    if (node != sentinel) {
        for (uint32_t position = 0; position != index;) {
            node = node->next;
            ++position;
            if (node == sentinel)
                break;
        }
    }
    const uint8_t *const record = reinterpret_cast<const uint8_t *>(&node->key);

    game::CGameSettings *const settings = game::CGameSettings::Current();
    settings->m_sessionPlayerCount = static_cast<int32_t>(ReadRecordDword(record, kRecordSessionPlayerCountOffset));
    settings->m_mapFileSize = static_cast<int32_t>(ReadRecordDword(record, kRecordMapFileSizeOffset));
    settings->m_298 = static_cast<int32_t>(ReadRecordDword(record, kRecordSettingsValueOffset));

    /* the message: the kind word, then the join-record layout (see SHostAnnounceMessage.hpp) */
    SHostAnnounceMessage message = {};
    message.kind = kNewHostMessageKind;
    {
        msvc6::MsvcWString playerName;
        config::CConfigManager::CopyPlayerName(&playerName);
        crt_wcsncpy(message.name, playerName.CStr(), kNameUnits);
        playerName.Free();
    }
    message.name[kNameUnits] = 0;
    message.recordByte4 = node->recordB4;
    message.engineAddress = LocalAddress();
    message.version0 = util::SAppGlobals::FileVersionMS();
    message.version1 = util::SAppGlobals::FileVersionLS();
    message.version2 = static_cast<uint32_t>(util::SAppGlobals::DisplayValue0());
    message.version3 = static_cast<uint32_t>(util::SAppGlobals::DisplayValue1());
    message.version4 = static_cast<uint32_t>(util::SAppGlobals::DisplayValue2());
    message.recordDword15B = ReadRecordDword(record, kRecordDword15BOffset);
    message.settings4A7 = settings->m_4a7;
    message.recordNeedsTest = record[kRecordByteNeedsTestOffset];
    message.recordValue = ReadRecordDword(record, kRecordValueOffset);

    /* the title of the name (the record's C string) with ".exe"; the file manager gets it (slot 13) */
    msvc6::MsvcString name;
    name.Init(reinterpret_cast<const char *>(record + kRecordNameOffset));
    msvc6::MsvcString title;
    S4R_FileTitle(&title, &name);
    msvc6::UnwindGuard releaseTitle([&] { title.ReleaseShared(); });
    name.Free();
    msvcp_string_append(&title, ".exe", 4);

    game::savegame::CGameChunkGeneral probe;
    probe.vptr = reinterpret_cast<const void *>(kChunkGeneralVtable);
    CRandomMaps *const fileManager = static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0());
    fileManager->CallResolveMapName(&title);

    /* the check fills the probe; its result is not used (the original reads the probe byte right after the call) */
    S4R_CheckSaveFileAddOns(title.CStr(), &probe);
    message.chunkByte83C = probe.b83c;

    /* the clients: the front one is erased while the list holds a whole client */
    game::net::CClientList *const clients = this->clients;
    while (ClientListHoldsWholeClient(clients))
        clients->EraseAt(0);

    clients->AddClient(node->key, 0u);

    game::net::CSimpleNet *const net = static_cast<game::net::CSimpleNet *>(engine);
    const uint32_t firstClientAddress = clients->AddressAt(0);
    net->CallSendPacket(firstClientAddress, kHostPacketId, &message, sizeof(message), 1, 1);
    S4R_Trace("GameHost.cpp: Got new Host %s", net->CallStoreAddressAndConvert(firstClientAddress));
    lobbyRequestStamp = winapi::winmm::timeGetTime();
    return true;
}

/* the hook entry of 0x577540 (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CGameHost_OnNewHostRecord(game::net::CGameHost *self, uint32_t index)
{
    const bool result = self->OnNewHostRecord(index);
    S4R_NO_TAIL_JUMP();
    return result;
}
