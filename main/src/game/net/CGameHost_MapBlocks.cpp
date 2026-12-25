/**
 * @file CGameHost_MapBlocks.cpp
 * @brief CGameHost: the map block handlers 0x5783F0 (request, handler table entry 0xD0) and 0x578840 (arrival, entry 0xD4)
 * @details
 *   CGameHost::OnMapBlockRequest (0x5783F0; thiscall, one stack argument: the message, read only for its null test; ret 4; al = 1).
 *   The name is a guess. The handlers are reached through the handler table (InstallHandlerTable, CGameHost.cpp), so no rebuilt
 *   caller calls them by address. CGameHost::OnMapBlockArrived (0x578840, see its comment at the end of the file) is in the same
 *   file. The stack bytes of the listing that were never initialised (the allocator bytes of the string temporaries) are not
 *   needed here: the string and CFile helpers build the same objects.
 *   - Argument not null: the sender's address comes from the engine (slot 9). The sender's slot (FindAddressSlot) gets a buffer
 *     of the map file size when it has none: the map file is read into it through an io::CFile opened on a copy of the map file
 *     name (mode 6). The slot's block count (unk78) is ceil(size / 0x300); the settings flag m_1ac[slot] is set to 1. The counter
 *     unkB8 goes up, and when it reaches 1 the event 0x50 (wParam 1) goes to the event engine.
 *   - Argument null: every slot with a buffer sends its next block (0x306 bytes: the kind 0x413, the block index, 0x300 bytes of
 *     the map) through the engine's slot 8 to the slot's address, and traces it. A slot whose blocks are all sent frees its
 *     buffer, resets its counters, and clears m_1ac[slot]; when unkB8 reaches 0 the event 0x50 (wParam 0) goes out.
 *   Not reproduced: the listing's uninitialised stack bytes after a short last block; the message is zero-filled there.
 *   Not exercised by the tests here (it needs a multiplayer game): unverified.
 */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/net/CGameHost.hpp"
#include "game/states/lobby/LobbyPreviewRefresh.hpp"
#include "io/CFile.hpp"
#include "msvc6_runtime.hpp"
#include "msvc6_string.h"

namespace {

/* one block of the map file, in bytes (the listing's 0x300) */
constexpr uint32_t kMapBlockSize = 0x300;
/* the block packet: the kind word (2 bytes), the block index (4 bytes), then one block */
constexpr uint32_t kMapBlockPacketSize = 6 + kMapBlockSize;
/* the kind of the block packet (the word written at the start of the packet) */
constexpr uint16_t kMapBlockKind = 0x413;
/* the kind of the engine's send that all these packets use (slot 8) */
constexpr uint32_t kMapBlockSendKind = 0xC21;

/* engine slot 9: the address of the current sender (thiscall, no argument) */
using EngineSenderAddressFn = uint32_t(CC_THISCALL *)(void *);
/* engine slot 8: send to an address (thiscall, six arguments: address, kind, buffer, size, queued flag, compress flag) */
using EngineSendFn = void(CC_THISCALL *)(void *, uint32_t, uint32_t, const void *, uint32_t, uint32_t, uint32_t);

/* the sender's address, from the engine (slot 9) */
uint32_t EngineSenderAddress(void *engine)
{
    return reinterpret_cast<EngineSenderAddressFn>(VFUNC(engine, 9))(engine);
}

/* a request from one sender: the buffer of the map file for its slot is read (see the file comment) */
void ReadMapFileForSlot(game::net::CGameHost &host, int32_t slot)
{
    game::CGameSettings *const settings = game::CGameSettings::Current();
    const uint32_t             size     = static_cast<uint32_t>(settings->m_mapFileSize);
    host.ownedPtr98[slot]               = msvc6::OperatorNew(size);

    /* the file name: a copy of the map file name (the listing's first string) */
    msvc6::MsvcString name = {};
    name.Assign(settings->m_mapFile);
    msvc6::UnwindGuard releaseName([&name] { name.ReleaseShared(); });

    io::CFile file;
    S4R_CFile_ctor(&file);
    msvc6::UnwindGuard destroyFile([&file] { S4R_CFile_dtor(&file); });
    S4R_CFile_Open(&file, &name, 6, FILE_H, 0);
    S4R_CFile_Read(&file, host.ownedPtr98[slot], size, 1, FILE_H, 0);
    S4R_CFile_Close(&file, FILE_H, 0);

    /* the first pending request starts the transfer: event 0x50 with wParam 1 */
    if (++host.unkB8 == 1) {
        engine::CEvn_Event ev(0x50u, 1u, 0u);
        engine::IEventEngine::Current()->SendAMessage(ev);
    }

    /* the number of blocks: size / 0x300, rounded up */
    const uint32_t blocks = size / kMapBlockSize + (size % kMapBlockSize != 0 ? 1u : 0u);
    host.unk78[slot]      = blocks;
    settings->m_1ac[slot] = 1;

    destroyFile.Dismiss();
    S4R_CFile_dtor(&file);
    releaseName.Dismiss();
    name.ReleaseShared();
}

/* the null argument: each slot with a buffer sends its next block, or finishes (see the file comment) */
void SendMapBlocksToAll(game::net::CGameHost &host)
{
    for (int32_t slot = 0; slot < 8; ++slot) {
        if (host.ownedPtr98[slot] == nullptr)
            continue;
        const uint32_t address = EngineSenderAddress(host.engine);
        const uint32_t block   = host.unk58[slot];
        if (block < host.unk78[slot]) {
            /* a packet of the block: the kind word, the index dword, then the data (a short last block is zero-filled here) */
            uint8_t        packet[kMapBlockPacketSize] = {};
            const uint16_t kind                        = kMapBlockKind;
            __builtin_memcpy(packet, &kind, sizeof(kind));
            __builtin_memcpy(packet + 2, &block, sizeof(block));
            const uint32_t size   = static_cast<uint32_t>(game::CGameSettings::Current()->m_mapFileSize);
            const uint32_t offset = block * kMapBlockSize;
            const uint32_t count  = offset + kMapBlockSize <= size ? kMapBlockSize : size - offset;
            __builtin_memcpy(packet + 6, static_cast<const uint8_t *>(host.ownedPtr98[slot]) + offset, count);
            reinterpret_cast<EngineSendFn>(VFUNC(host.engine, 8))(host.engine, address, kMapBlockSendKind, packet, kMapBlockPacketSize, 1, 1);
            S4R_Trace("GameHost.cpp: Map block sent. Block %d!", block);
            host.unk58[slot] = block + 1;
            continue;
        }
        /* every block of this slot is sent: free the buffer and reset the slot */
        if (host.ownedPtr98[slot] != nullptr) {
            msvc6::OperatorDelete(host.ownedPtr98[slot]);
            host.ownedPtr98[slot] = nullptr;
        }
        host.unk58[slot] = 0;
        if (--host.unkB8 == 0) {
            engine::CEvn_Event ev(0x50u, 0u, 0u);
            engine::IEventEngine::Current()->SendAMessage(ev);
        }
        game::CGameSettings::Current()->m_1ac[slot] = 0;
    }
}

} /* namespace */

/* 0x5783F0 (handler table entry 0xD0; thiscall, one stack argument: the message; ret 4; al = 1): see the file comment */
bool game::net::CGameHost::OnMapBlockRequest(const void *arg)
{
    if (arg == nullptr) {
        SendMapBlocksToAll(*this);
        return true;
    }
    const int32_t slot = S4R_CGameSettings_FindAddressSlot(static_cast<int32_t>(EngineSenderAddress(engine)));
    if (ownedPtr98[slot] == nullptr)
        ReadMapFileForSlot(*this, slot);
    return true;
}

/* the map file is written from the received blocks (0x578840: the listing's CFile at the frame, mode 0xA, name = a copy of the map
   file name): the file is opened, the whole map data (m_mapFileSize bytes) is written, and the file is closed and destroyed */
namespace {

void WriteReceivedMap(game::net::CGameHost &host)
{
    game::CGameSettings *const settings = game::CGameSettings::Current();
    msvc6::MsvcString name = {};
    name.Assign(settings->m_mapFile);
    msvc6::UnwindGuard releaseName([&name] { name.ReleaseShared(); });
    io::CFile file;
    S4R_CFile_ctor(&file);
    msvc6::UnwindGuard destroyFile([&file] { S4R_CFile_dtor(&file); });
    S4R_CFile_Open(&file, &name, 0xA, FILE_H, 0);
    S4R_CFile_Write(&file, host.unk44, static_cast<size_t>(settings->m_mapFileSize), 1, FILE_H, 0);
    S4R_CFile_Close(&file, FILE_H, 0);
    destroyFile.Dismiss();
    S4R_CFile_dtor(&file);
    releaseName.Dismiss();
    name.ReleaseShared();
}

} /* namespace */

/* 0x578840 (handler table entry 0xD4; thiscall, one stack argument: the record; ret 4; al = 1): a map block arrives. Without a
   request (unk4C clear) the block is traced as unrequested. Else its index (the first dword of the record) is stored in the map
   buffer (unk44) unless already received (unk48). When every block has arrived, the map file is written, the buffers are freed,
   and the map is checked (CheckMap): a valid map pushes the message box 0x970 and the state 0x4CBEF0; otherwise the map is loaded
   (LoadMap, then the lobby preview). Both paths send the event 0x50 first. */
bool game::net::CGameHost::OnMapBlockArrived(const void *record)
{
    /* the record is copied into a frame buffer: the index dword, then one block. A longer record is cut here (the original overran
       the frame); the bytes past the record are zero. */
    uint8_t buffer[4 + kMapBlockSize] = {};
    const uint32_t length = ReceivedPayloadLength() & 0xFFFFu;
    __builtin_memcpy(buffer, record, length < sizeof(buffer) ? length : sizeof(buffer));
    uint32_t index = 0;
    __builtin_memcpy(&index, buffer, sizeof(index));

    if (unk4C == 0) {
        S4R_Trace("GameHost.cpp: Mapdata block %d without request got !!", index);
        return true;
    }

    /* the received flags (unk48, one byte per block): a block that is already here is ignored */
    uint8_t *const received = static_cast<uint8_t *>(unk48);
    if (received[index] != 0)
        return true;
    /* the last block is the rest of the map file; the others are whole blocks */
    const uint32_t count = index == unk54 - 1 ? static_cast<uint32_t>(game::CGameSettings::Current()->m_mapFileSize) % kMapBlockSize
                                              : kMapBlockSize;
    __builtin_memcpy(static_cast<uint8_t *>(unk44) + index * kMapBlockSize, buffer + 4, count);
    received[index] = 1;
    ++unk50;
    S4R_Trace("GameHost.cpp: Map block arrived. Got block %d, count is %d/%d!", index, unk50, unk54);
    if (unk54 != unk50)
        return true;

    /* all blocks are here */
    unk4C = 0;
    WriteReceivedMap(*this);
    msvc6::OperatorDelete(unk48);
    unk48 = nullptr;
    msvc6::OperatorDelete(unk44);
    unk44 = nullptr;

    game::CGameSettings *const settings = game::CGameSettings::Current();
    if (settings->CheckMap(settings->m_mapFile, settings->m_mapChecksum)) {
        engine::CEvn_Event ev(0x50u, 0u, 0u);
        engine::IEventEngine::Current()->SendAMessage(ev);
        game::CGameStateHandler::PushStateInlined(reinterpret_cast<GameStateFactory>(static_cast<uintptr_t>(0x004DC020u)), 0x970);
        game::CGameStateHandler::PushStateInlined(reinterpret_cast<GameStateFactory>(static_cast<uintptr_t>(0x004CBEF0u)), 0);
        game::CGameStateHandler::StateListChanged() = 1;
    } else {
        /* the last two LoadMap flags of the listing: m_4ad & m_4a7 (the one before the last) and m_usePlayerName2 & m_4a7 (the last) */
        const int32_t flagAnd = settings->m_4ad & settings->m_4a7;
        const int32_t flagUse = settings->m_usePlayerName2 & settings->m_4a7;
        /* LoadMap takes its name by value: the callee owns the copy */
        msvc6::MsvcString name = {};
        name.Assign(settings->m_mapFile);
        settings->LoadMap(name, 0, settings->m_hostAddress, 1, 1, 0, -1, -1, flagAnd, flagUse);
        S4R_LobbyPreviewRefresh_57D0B0();
        engine::CEvn_Event ev(0x50u, 0u, 0u);
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
    return true;
}

/* the hook entry of 0x578840 (thiscall, one stack argument; ret 4) */
bool CC_THISCALL S4R_CGameHost_OnMapBlockArrived(game::net::CGameHost *self, const void *record)
{
    const bool result = self->OnMapBlockArrived(record);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of 0x5783F0 (thiscall, one stack argument; ret 4) */
bool CC_THISCALL S4R_CGameHost_OnMapBlockRequest(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnMapBlockRequest(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}
