/**
 * @file CGameHost_Mid.cpp
 * @brief CGameHost: four message box handlers and two stack-reset handlers of the handler table, and the send to the host address
 * @details
 *   CGameHost (CGameHost.hpp): 0x5778A0, 0x577970, 0x577A20 and 0x57B400 (handler table entries 0xB8, 0xE4, 0xE8 and 0x100;
 *   the same body with the text id 0x96A, 0x96C, 0x96E and 0x9BE; the second state of 0x577A20 is the main menu), 0x57A5C0
 *   (table entry 0x48) and 0x57A970 (table entry 0x68), and 0x57B250 (the SendToEachClient shape, sent to the host address only).
 *   The names are guesses from the bodies. Not exercised in a test: they need a multiplayer game.
 *   Not ported here: 0x579260, 0x57AE70, 0x57AF90 and 0x578D70 (see the report in the commit message). 0x577120 (the game settings
 *   packet) and 0x57ADC0 (the single event record) are at the end of this file.
 */
#include "s4.h"
#include "game/states/StateFactories.hpp"
#include "UnwindGuard.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CMessageStack.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/net/CSimpleNet.hpp"
#include "CInputProcessor.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "util/BoundedCopy.hpp"

namespace {

/* the body of the four message box handlers: the message box state (factory 0x4DC020, CStateMessageBox::Create) with the text id,
   then the second state (factory and parameter), both at the end of the state list (PushStateInlined, the same as StateList::PushBack),
   then the list-changed flag is set */
void PushMessageBoxThen(int textId, GameStateFactory nextFactory, int nextParam)
{
    game::CGameStateHandler::PushStateInlined(STATE_MESSAGE, textId);
    game::CGameStateHandler::PushStateInlined(nextFactory, nextParam);
    game::CGameStateHandler::StateListChanged() = 1;
}

/* the statement of the database report (0x664078, the original's format), its argument "Team" (0x6640C0) and the two traces
   (0x664044 and 0x664004) */
const char kPlayerClanStatement[] = "{ ? = CALL proc_addtogame_playerclan( %d, %d, %d, 1, '%s', %d, '' ) }";
const char kPlayerClanTeam[]      = "Team";
const char kPlayerClanFailed[]    = "BBGC: Error executing of proc_add_to_playerclan!";
const char kPlayerClanResult[]    = "BBGC: Error occured during proc_add_to_playerclan for host: %d!";

/* the tail of 0x57A970 and 0x57A5C0: the message stacks are made again for the session. A block of 0x65C bytes (game_new) is
   set up by CMessageStacks::Construct (0x57DCF0) with the session's player count, the second argument
   (timeDelayMs * 0xE6C2B449 >> 38: the multiply-shift the original uses for its constant divisor, kept as it is) and the tick m_298.
   this->stacks gets the result (null without the block). Each player below the count whose type (m_playerType, +0x5C) is 2 or 3
   gets SetPlayerFlag(player, 1) on the stacks. Last, the event 0x18 with wParam = the address of the settings pointer (0x7B65C0)
   and lParam 0 goes to the event engine.
   Exception frame of the original: state 0 (the block) deletes the block when a throw leaves it; state 1 (the event) destroys the
   event through its destructor import 0x5C10A0 when a throw leaves it. The block guard is dismissed once the event exists. */
void RebuildStacksAndNotify(game::net::CGameHost &host)
{
    void *const block = game_new(0x65C);
    msvc6::UnwindGuard freeBlock([block] { game_delete(block); });
    game::net::CMessageStacks *made = nullptr;
    if (block != nullptr) {
        const uint32_t quotient = static_cast<uint32_t>(
            (static_cast<uint64_t>(static_cast<uint32_t>(game::CGameSettings::Current()->timeDelayMs)) * 0xE6C2B449u) >> 38);
        made = reinterpret_cast<game::net::CMessageStacks *>(block)->Construct(
            game::CGameSettings::Current()->m_sessionPlayerCount, static_cast<int>(quotient), game::CGameSettings::Current()->m_298);
    }
    host.stacks = made; /* the original stores the result after Construct returns: the old stacks stay when it throws */
    for (uint32_t player = 0; player < static_cast<uint32_t>(game::CGameSettings::Current()->m_sessionPlayerCount); ++player) {
        const int type = game::CGameSettings::Current()->m_playerType[player];
        if (type == 2 || type == 3)
            host.stacks->SetPlayerFlag(static_cast<int>(player), 1);
    }
    engine::CEvn_Event ev(0x18u, reinterpret_cast<unsigned>(&::game::CGameSettings::Current()), 0u);
    msvc6::UnwindGuard destroyEvent([&ev] { ((void(CC_THISCALL *)(void *))IAT_PTR(0x005C10A0u))(&ev); });
    freeBlock.Dismiss();
    engine::IEventEngine::Current()->SendAMessage(ev);
    destroyEvent.Dismiss();
}

} /* namespace */

/* 0x5778A0 (handler table slot 0xB8; thiscall, one stack argument that is not read; ret 4; al = 1): text 0x96A, then the state 0x4CBEF0 with 0 */
bool game::net::CGameHost::OnShowMessage96A(const void *)
{
    PushMessageBoxThen(0x96A, STATE_LOBBY_CONNECT, 0);
    return true;
}

/* 0x577970 (handler table slot 0xE4; the same body as 0x5778A0): text 0x96C, then the state 0x4CBEF0 with 0 */
bool game::net::CGameHost::OnShowMessage96C(const void *)
{
    PushMessageBoxThen(0x96C, STATE_LOBBY_CONNECT, 0);
    return true;
}

/* 0x577A20 (handler table slot 0xE8; the same body): text 0x96E, then the main menu state 0x4D4A40 with 0 */
bool game::net::CGameHost::OnShowMessage96E(const void *)
{
    PushMessageBoxThen(0x96E, STATE_MAIN_MENU, 0);
    return true;
}

/* 0x57B400 (handler table slot 0x100; the same body): text 0x9BE, then the state 0x4CBEF0 with 0 */
bool game::net::CGameHost::OnShowMessage9BE(const void *)
{
    PushMessageBoxThen(0x9BE, STATE_LOBBY_CONNECT, 0);
    return true;
}

/* 0x57A5C0 (handler table slot 0x48; thiscall, one stack argument that is not read; ret 4; al = 1): when deliverAsync is set,
   SendToEachClient(0x3F9, no payload, no extra, sendMode 1) runs once for every client, and each of those calls already sends to
   all clients (the original's loop, kept: a bug of the original); then RebuildStacksAndNotify. */
bool game::net::CGameHost::OnStacksResetAndSend3F9(const void *)
{
    if (deliverAsync) {
        const int32_t count = clients->Count();
        for (int32_t i = 0; i < count; ++i)
            SendToEachClient(0x3F9, nullptr, 0u, nullptr, 0u, 1u);
    }
    RebuildStacksAndNotify(*this);
    return true;
}

/* 0x579260 (handler table slot 0x20; thiscall, one stack argument that is not read; ret 4; al = 0, always false): the send target
   gets 0x406 (S4R_ListForward, 0). Then, unless the settings' flag +0x4A7 is zero or the game is a loaded save (+0x294), the slot of
   the host address is the first index i with m_address[i] == m_hostAddress (no bound: a bug of the original, kept). The statement
   proc_addtogame_playerclan gets m_dbGameId, m_dbPlayerId[i], m_race[i], "Team" and m_slot[i] (crt sprintf, 0x400 bytes). The
   database connection (+0xA31AF0; without one the function ends) gets it through its slot 3 (stdcall: connection, statement, result).
   A failed call is traced, and a nonzero result is traced with its number. The name is a guess. */
bool game::net::CGameHost::OnReportPlayerClan(const void *)
{
    S4R_ListForward(sendTarget, 0x406u, 0u);
    game::CGameSettings *const settings = game::CGameSettings::Current();
    if (settings->m_4a7 == 0 || settings->m_isSavegame != 0)
        return false;
    int32_t index = 0;
    while (settings->m_address[index] != settings->m_hostAddress) /* the original's search has no bound (kept) */
        ++index;
    char sql[0x400];
    crt_sprintf(sql, kPlayerClanStatement, settings->m_dbGameId, settings->m_dbPlayerId[index], settings->m_race[index],
                kPlayerClanTeam, settings->m_slot[index]);
    void *const db = DatabaseConnection();
    if (db == nullptr)
        return false;
    int  result = 0;
    const bool ok = ((bool (CC_STDCALL *)(void *, const char *, int *))VFUNC(db, 3))(db, sql, &result);
    if (!ok) {
        BBSupportTracePrintF(1, kPlayerClanFailed);
        return false;
    }
    if (result != 0)
        BBSupportTracePrintF(1, kPlayerClanResult, result);
    return false;
}

/* 0x57AE70 (handler table slot 0x104; thiscall, one stack argument: the message; ret 4; al = 1). The message: the word kind, the
   dword at +2 (its low nibble is the event count), the player byte at +6 (its low nibble plus 1 is the 1-based player), the tick
   dword at +7, then the events from +0xB, each 0x20 bytes (a CEvn_Logic built in place in the message) followed by logic1c bytes
   of data. When the stacks already have the tick's state for the player (HasStateAt), nothing else happens. Else SetStateAt
   (tick, player - 1, count) runs, the sync sums take tick - Tick2() (syncSum[player-1] and syncSamples[player-1]), and every event
   gets extra = tick, player = the 1-based player, and, when logic1c is not zero, a copy of its data (operator new) at logic18.
   An event goes to AddEvent when the channel-0 stack of the player has flag 0. */
bool game::net::CGameHost::OnEventPacket(const void *message)
{
    const uint8_t *const msg = static_cast<const uint8_t *>(message);
    const uint8_t        player = static_cast<uint8_t>((msg[6] & 0xF) + 1);
    uint32_t             count = 0;
    int32_t              tick = 0;
    __builtin_memcpy(&count, msg + 2, sizeof(count));
    count &= 0xF;
    __builtin_memcpy(&tick, msg + 7, sizeof(tick));
    if (stacks->HasStateAt(tick, static_cast<uint8_t>(player - 1)))
        return true;
    stacks->SetStateAt(tick, static_cast<uint32_t>(player - 1), count);
    const int32_t delta = tick - Tick2();
    syncSum[player - 1] += delta;
    syncSamples[player - 1] += 1;
    const uint8_t *events = msg + 0xB;
    for (uint32_t i = 0; i < count; ++i) {
        engine::CEvn_Logic *const ev = reinterpret_cast<engine::CEvn_Logic *>(const_cast<uint8_t *>(events));
        events += sizeof(engine::CEvn_Logic);
        ev->extra = static_cast<unsigned>(tick);
        ev->player = player;
        const uint16_t len = ev->logic1c;
        if (len != 0) {
            void *const block = game_new(len);
            ev->logic18 = static_cast<unsigned>(reinterpret_cast<uintptr_t>(block));
            __builtin_memcpy(block, events, len);
            events += len;
        }
        if (game::net::CMessageStack *const channel0 = *stacks->At(0, player - 1); channel0->flag == 0)
            stacks->AddEvent(ev);
    }
    return true;
}

/* 0x5746B0 (thiscall, no stack argument; ret 0; returns eax): the payload length of the received packet, the engine's slot 10
   result less the two bytes of the message kind. */
uint32_t game::net::CGameHost::ReceivedPayloadLength()
{
    return static_cast<game::net::CSimpleNet *>(engine)->ReturnDword19C() - 2u;
}

/* 0x57AF90 (thiscall, one stack argument: the record; ret 4; returns al = 1): the record (the low word of the payload length) is
   copied to the global buffer at 0xA3129C, which overlaps the event's fields: type 0xA312A0, wParam 0xA312A4, lParam 0xA312A8,
   logic block 0xA312B4, logic length 0xA312B8, player 0xA312BA. A nonzero block pointer is redirected to the bytes behind the
   record (0xA312BC). A CEvn_Logic built from them goes to SendAMessage. The globals are not named yet. The name is a guess. */
bool game::net::CGameHost::OnRecordEvent(const void *record)
{
    alignas(4) static uint8_t storage[0x424]; /* 0xA3129C: a CEvn_Logic with its data block behind it */
    const uintptr_t kBuffer = reinterpret_cast<uintptr_t>(storage), kType = kBuffer + 4, kWParam = kBuffer + 8, kLParam = kBuffer + 0xC;
    const uintptr_t kBlockPtr = kBuffer + 0x18, kBlockArea = kBuffer + 0x20, kLogicLen = kBuffer + 0x1C, kPlayer = kBuffer + 0x1E;
    const uint16_t length = static_cast<uint16_t>(ReceivedPayloadLength());
    __builtin_memcpy(reinterpret_cast<void *>(kBuffer), record, length);
    uint32_t logicBlock = *reinterpret_cast<const uint32_t *>(kBlockPtr);
    if (logicBlock != 0) {
        logicBlock = static_cast<uint32_t>(kBlockArea);
        *reinterpret_cast<uint32_t *>(kBlockPtr) = logicBlock;
    }
    engine::CEvn_Logic ev(*reinterpret_cast<const uint32_t *>(kType), *reinterpret_cast<const uint32_t *>(kWParam),
                          *reinterpret_cast<const uint8_t *>(kPlayer));
    ev.lParam = *reinterpret_cast<const uint32_t *>(kLParam);
    ev.logic18 = logicBlock;
    ev.logic1c = *reinterpret_cast<const uint16_t *>(kLogicLen);
    engine::IEventEngine::Current()->SendAMessage(ev);
    return true;
}

/* 0x57A970 (handler table slot 0x68; thiscall, one stack argument that is not read; ret 4; al = 1): RebuildStacksAndNotify only */
bool game::net::CGameHost::OnStacksReset(const void *)
{
    RebuildStacksAndNotify(*this);
    return true;
}

/* 0x57B250 (thiscall, six stack arguments: kind, payload, payloadLen, extra, extraLen, sendMode; ret 0x18): the SendToEachClient
   shape without its checks: there is no deliverAsync test and no loop over the clients. The message is the word kind, then
   payloadLen bytes of payload (when it is not null), then extraLen bytes of extra (when it is not null); its size is
   payloadLen + extraLen + 2. The flag is 0 for the kinds 0x41F, 3 and 0x410, else 1. When the engine (+0xC4) is not null, it gets
   one packet to the host address of the game settings (m_hostAddress, +0x2C): (address, 0xC21, message, size, sendMode, flag).
   A message above 0x404 bytes is not sent; the original has no such check (docs/rebuild-differences.md). The callers read no eax after the call (checked:
   0x5782C7, 0x57A872, 0x578E9D, and the wrappers 0x57D3F0 and 0x57D3B0 reach 0x4CECF4, which sets al). */
void game::net::CGameHost::SendToHostAddress(int32_t kind, const void *payload, uint32_t payloadLen, const void *extra,
                                             uint32_t extraLen, uint32_t sendMode)
{
    const uint32_t size = payloadLen + extraLen + 2;
    uint8_t        message[0x404];
    if (size > sizeof(message))
        return;
    *reinterpret_cast<uint16_t *>(message) = static_cast<uint16_t>(kind);
    if (payload)
        __builtin_memcpy(message + 2, payload, payloadLen);
    if (extra)
        __builtin_memcpy(message + 2 + payloadLen, extra, extraLen);
    const uint32_t flag = (kind == 0x41F || kind == 3 || kind == 0x410) ? 0u : 1u;
    CSimpleNet *const net = static_cast<CSimpleNet *>(engine);
    if (net == nullptr)
        return;
    net->CallSendPacket(static_cast<uint32_t>(game::CGameSettings::Current()->m_hostAddress), 0xC21u, message, size, sendMode, flag);
}

bool CC_THISCALL S4R_CGameHost_OnRecordEvent(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnRecordEvent(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnEventPacket(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnEventPacket(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnReportPlayerClan(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnReportPlayerClan(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the thunks of the handlers and of SendToHostAddress (the original's entry points; see the header) */
bool CC_THISCALL S4R_CGameHost_OnShowMessage96A(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnShowMessage96A(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnShowMessage96C(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnShowMessage96C(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnShowMessage96E(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnShowMessage96E(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnShowMessage9BE(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnShowMessage9BE(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnStacksResetAndSend3F9(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnStacksResetAndSend3F9(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnStacksReset(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnStacksReset(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CGameHost_SendToHostAddress(game::net::CGameHost *self, int32_t kind, const void *payload, uint32_t payloadLen,
                                                 const void *extra, uint32_t extraLen, uint32_t sendMode)
{
    self->SendToHostAddress(kind, payload, payloadLen, extra, extraLen, sendMode);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CGameHost_ReceivedPayloadLength(game::net::CGameHost *self)
{
    const uint32_t result = self->ReceivedPayloadLength();
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace {

/* the wide and the narrow empty string that the original uses for a null text (the Nullstr globals 0x5C14D8 and 0x5C1478) */
const wchar_t kEmptyWide[1]  = {0};
const char    kEmptyNarrow[1] = {0};

/* the event global of 0x57ADC0 (0xA316C0): a CEvn_Logic filled from the received record, with its data block behind it (+0x20) */
engine::CEvn_Logic &ReceivedRecordEvent()
{
    alignas(4) static uint8_t storage[0x420];
    return *reinterpret_cast<engine::CEvn_Logic *>(storage);
}

/* stores a value at a packed (unaligned) offset of the packet; the offsets are the original's byte positions */
template <typename T> void PutPacked(uint8_t *packet, unsigned offset, T value)
{
    __builtin_memcpy(packet + offset, &value, sizeof(value));
}

} /* namespace */

/* 0x57ADC0 (handler table slot 0x84; thiscall, one stack argument: the record; ret 4; al = 1): the record (the payload length from
   ReceivedPayloadLength; the original copies it into the global without a bound) is the CEvn_Logic of the global. When its logic18 is
   set, a block of logic1c bytes is made (operator new, game_new) and the data behind the event is copied there. Then the event goes
   to AddEvent unless HasQueuedMessage holds and the sender's channel-0 stack (At(0, player - 1)) has flag 0. The name is a guess. */
bool game::net::CGameHost::OnSingleEventRecord(const void *record)
{
    engine::CEvn_Logic &ev = ReceivedRecordEvent();
    const uint16_t      length = static_cast<uint16_t>(ReceivedPayloadLength());
    __builtin_memcpy(&ev, record, length);
    if (ev.logic18 != 0) {
        const uint16_t logicLength = ev.logic1c;
        void *const    block = game_new(logicLength);
        ev.logic18 = static_cast<unsigned>(reinterpret_cast<uintptr_t>(block));
        __builtin_memcpy(block, reinterpret_cast<const uint8_t *>(&ev) + sizeof(engine::CEvn_Logic), logicLength);
    }
    if (stacks->HasQueuedMessage(&ev) && (*stacks->At(0, static_cast<int>(ev.player) - 1))->flag == 0)
        return true;
    stacks->AddEvent(&ev);
    return true;
}

/* 0x577120 (handler table slot 0x8C; thiscall, one stack argument that is not read; ret 4; al = 1): the game settings packet, 0x162
   bytes: the kind word 0x3FE, the name (wide, up to 0x40 units, at 2), the map file (narrow, 0x100 bytes, at 0x42) and the settings fields
   packed at their byte positions (the writes come first, in the original's order): m_249 (+0x14A), m_mapChecksum (+0x142),
   m_sessionPlayerCount (+0x14B), openSlotCount (+0x14F), m_mapFileSize (+0x146), m_280 has text (+0x153), m_dbGameId (+0x154), m_4a8 (+0x158),
   m_isSavegame (+0x15C), m_298 (+0x15D), addOnFlags (+0x161). The map file is written last, so a long name overwrites the checksum bytes
   (the original's order, kept). The packet goes to the engine's address (slot 9, no argument) through the engine's slot 8 (kind 0xC21,
   sendMode 0, flag 1). The names of the packet fields are guesses from the settings' names. */
bool game::net::CGameHost::OnSendGameSettings(const void *)
{
    game::CGameSettings *const settings = game::CGameSettings::Current();
    uint8_t                    packet[0x404] = {};
    const uint16_t             kind = 0x3FE;
    __builtin_memcpy(packet, &kind, sizeof(kind));
    PutPacked<uint8_t>(packet, 0x14A, settings->m_249);
    PutPacked(packet, 0x14F, settings->openSlotCount);
    PutPacked(packet, 0x142, settings->m_mapChecksum);
    PutPacked(packet, 0x14B, settings->m_sessionPlayerCount);
    PutPacked(packet, 0x146, settings->m_mapFileSize);
    PutPacked<uint8_t>(packet, 0x153, settings->m_280.len != 0);
    PutPacked(packet, 0x15C, settings->m_isSavegame);
    PutPacked(packet, 0x15D, settings->m_298);
    PutPacked(packet, 0x154, settings->m_dbGameId);
    PutPacked(packet, 0x158, settings->m_4a8);
    PutPacked(packet, 0x161, settings->addOnFlags);
    const wchar_t *const name = settings->m_name.ptr != nullptr ? settings->m_name.ptr : kEmptyWide;
    /* bug of the original kept: the name may take 0x40 units from +2, and the map file at +0x42 then overwrites its tail */
    util::BoundedCopy::Words(reinterpret_cast<uint16_t *>(packet + 0x02), reinterpret_cast<const uint16_t *>(name), 0x40);
    const char *const mapFile = settings->m_mapFile.ptr != nullptr ? settings->m_mapFile.ptr : kEmptyNarrow;
    util::BoundedCopy::Chars(reinterpret_cast<char *>(packet + 0x42), mapFile, 0x100);
    game::net::CSimpleNet *const net = static_cast<game::net::CSimpleNet *>(engine);
    const unsigned address = net->ReturnDword17C();
    net->CallSendPacket(address, 0xC21, packet, 0x162, 0, 1);
    return true;
}

bool CC_THISCALL S4R_CGameHost_OnSingleEventRecord(game::net::CGameHost *self, const void *record)
{
    const bool result = self->OnSingleEventRecord(record);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnSendGameSettings(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnSendGameSettings(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}
