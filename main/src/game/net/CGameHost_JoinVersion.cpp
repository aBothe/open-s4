/**
 * @file CGameHost_JoinVersion.cpp
 * @brief CGameHost::OnJoinRecordFromClient: the host's handler of a client's join record (SJoinRecord, kind 0x3F5)
 * @details
 *   0x57A310 (handler table slot 0x40; thiscall, one stack argument: the message; ret 4; al = 1). The name is a guess.
 *   The version words of the record are compared with SAppGlobals (FileVersionMS and FileVersionLS) and with the three
 *   checksums that the traces name (config, script, gfx index). The client's address is registered at a slot through
 *   0x572ED0, which is not rebuilt: it is called through its address (the client list's insert with a growing vector).
 *   The database statement and its traces are the original's; the statement's flag argument is 0 (the host's report in
 *   CGameHost_Mid.cpp uses 1 and another trace text).
 */
#include "s4.h"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "CInputProcessor.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CSimpleNet.hpp"
#include "game/net/SJoinRecord.hpp"
#include "util/SAppGlobals.hpp"

namespace {

/* the statement of the database report (0x664420) and its texts (0x6640C0 "Team", 0x664044, 0x6643DC) */
const char kJoinClanStatement[] = "{ ? = CALL proc_addtogame_playerclan( %d, %d, %d, 0, '%s', %d, '' ) }";
const char kJoinClanTeam[]      = "Team";
const char kJoinClanFailed[]    = "BBGC: Error executing of proc_add_to_playerclan!";
const char kJoinClanResult[]    = "BBGC: Error occured during proc_add_to_playerclan for a player: %d!";

/* 0x572ED0 (thiscall, two stack arguments: the address, then the slot; ret 8; not rebuilt): the client list takes the address for
   the slot (its name is a guess; the function grows the vector and copies the clients with exception frames) */
void InsertClientAddress(game::net::CClientList *clients, uint32_t address, uint32_t slot)
{
    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))0x00572ED0)(clients, address, slot);
}

} // namespace

/* 0x57A310 (handler table slot 0x40; thiscall, one stack argument: the join record of the client (the message); ret 4; al = 1).
   Without deliverAsync the send target gets 0x3F6 (S4R_ListForward, 0) and nothing else. A null message does nothing more.
   Else the sender's address is read from the engine (slot 9, a plain field read) and the record is copied. The record's version
   words are checked: FileVersionMS and FileVersionLS (the first pair, no trace), then the config checksum (traced), the script
   checksum (traced) and the gfx index checksum (traced). A failed check gets the word 0x418 back to the sender. When the sender is
   already in the client list the trace says so; else, when its address is one of the settings' addresses (the first nine
   entries below the session count), it is registered (0x572ED0), the word 0x409 goes back, and the database report runs.
   Last, 0x3F6 goes to the send target when the client count is the human count minus one.
   The check names follow the trace texts; the globals are the ones WinMain reads (SAppGlobals), their use here is a guess. */
bool game::net::CGameHost::OnJoinRecordFromClient(const void *message)
{
    if (!deliverAsync) {
        S4R_ListForward(sendTarget, 0x3F6u, 0u);
        return true;
    }
    if (message == nullptr)
        return true;

    auto *const net = static_cast<CSimpleNet *>(engine);
    const uint32_t sender = net->ReturnDword17C();

    /* the record is copied into a local; the original copies the whole length (its frame is 0x46C bytes), only the record's
       0x64 bytes are read here */
    const uint32_t length = ReceivedPayloadLength() & 0xFFFFu;
    SJoinRecord received{};
    __builtin_memcpy(&received, message, length < sizeof(received) ? length : sizeof(received));

    /* the version pair: no trace on a mismatch */
    bool accepted = received.version0 == util::SAppGlobals::FileVersionMS() &&
                    received.version1 == util::SAppGlobals::FileVersionLS();
    /* the three checksums, named by their traces; the globals are the ones SAppGlobals names DisplayValue0..2 */
    if (received.version2 != static_cast<uint32_t>(util::SAppGlobals::DisplayValue0())) {
        S4R_Trace("GameHost: Config files CRC mismatch!");
        accepted = false;
    }
    if (received.version3 != static_cast<uint32_t>(util::SAppGlobals::DisplayValue1())) {
        S4R_Trace("GameHost: Script files CRC mismatch!");
        accepted = false;
    }
    const bool gfxIndexOk = received.version4 == static_cast<uint32_t>(util::SAppGlobals::DisplayValue2());
    if (!gfxIndexOk)
        S4R_Trace("GameHost: Gfx index files CRC mismatch!");

    if (!(accepted && gfxIndexOk)) {
        uint16_t rejectKind = 0x418;
        net->CallSendPacket(sender, 0xC21u, &rejectKind, 2, 1, 1);
    }

    CClientList *const clientList = clients;
    if (clientList->ContainsAddress(sender)) {
        S4R_Trace("CGameHost: RegConnect for IP %s already got !!", net->CallStoreAddressAndConvert(sender));
    } else {
        game::CGameSettings *const settings = game::CGameSettings::Current();
        const uint32_t sessionCount = static_cast<uint32_t>(settings->m_sessionPlayerCount);
        uint32_t index = 0;
        bool known = false;
        for (; index < sessionCount; ++index) {
            if (static_cast<uint32_t>(settings->m_address[index]) == sender) {
                known = true;
                break;
            }
        }

        if (!known) {
            S4R_Trace("CGameHost: Unknown Client IP %s tried to connect :( !!!", net->CallStoreAddressAndConvert(sender));
        } else {
            InsertClientAddress(clientList, sender, index);
            uint16_t acceptKind = 0x409;
            net->CallSendPacket(sender, 0xC21u, &acceptKind, 2, 1, 1);
            S4R_Trace("CGameHost: RegConnect IP %s", net->CallStoreAddressAndConvert(sender));

            /* the slot of the sender for the statement: the first of the nine entries with its address; the index 8 gives 0
               and no entry gives 9, which reads the next array (the original does the same) */
            uint32_t slot = 0;
            while (slot < 9 && static_cast<uint32_t>(settings->m_address[slot]) != sender)
                ++slot;
            if (slot == 8)
                slot = 0;

            char statement[0x400];
            crt_sprintf(statement, kJoinClanStatement, settings->m_dbGameId, settings->m_dbPlayerId[slot],
                        settings->m_race[slot], kJoinClanTeam, settings->m_slot[slot]);
            void *const database = DatabaseConnection();
            if (database != nullptr) {
                int result = 0;
                const bool executed =
                    ((bool (CC_STDCALL *)(void *, const char *, int *))VFUNC(database, 3))(database, statement, &result);
                if (!executed)
                    BBSupportTracePrintF(1, kJoinClanFailed);
                else if (result != 0)
                    BBSupportTracePrintF(1, kJoinClanResult, result);
            }
        }
    }

    /* the tail: the client count against the human count minus one (Count is 0 without a list) */
    const int32_t clientCount = clientList->Count();
    if (clientCount == game::CGameSettings::Current()->CountHumans() - 1)
        S4R_ListForward(sendTarget, 0x3F6u, 0u);
    return true;
}

bool CC_THISCALL S4R_CGameHost_OnJoinRecordFromClient(game::net::CGameHost *self, const void *message)
{
    const bool result = self->OnJoinRecordFromClient(message);
    S4R_NO_TAIL_JUMP();
    return result;
}
