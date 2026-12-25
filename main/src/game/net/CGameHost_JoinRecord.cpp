/**
 * @file CGameHost_JoinRecord.cpp
 * @brief CGameHost::OnJoinRecord (handler table slot 0x5C): the join record to the host, or the client list refresh
 * @details
 *   0x57A7A0 (thiscall, one stack argument (the mode); ret 4; al = 1), handler table entry 0x5C.
 *   mode 1: the record (SJoinRecord: the name from CopyPlayerName, the engine's slot 4 address, the five version globals and
 *   the settings byte at +0x4A7) goes to the host as kind 0x3F5 (100 bytes, sendMode 1) through SendToHostAddress.
 *   any other mode: the host address of the settings is replaced by the engine's slot 9 address in the settings' +0xA4 array
 *   (the nine player addresses) when it was the old host address; then "Filling client list" is traced, and every nonzero
 *   address that differs from the engine's slot 4 address is added to the client list (0x572ED0, not rebuilt) and traced.
 *   The name is a guess. Not exercised by a test: it needs a multiplayer join.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "config/CConfigManager.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/SJoinRecord.hpp"

using game::net::CGameHost;
using game::net::SJoinRecord;

namespace {

/* the wide literal copy of wcsncpy(dst, src, count): copies up to count units, stops after a zero unit (which is copied) */
void CopyNameUnits(wchar_t *dst, const wchar_t *src, unsigned count)
{
    unsigned i = 0;
    for (; i < count && src[i] != 0; ++i)
        dst[i] = src[i];
    for (; i < count; ++i)
        dst[i] = 0;
}

/* 0x572ED0 (thiscall on the client list, two stack arguments: the address, the index; callee cleans; not rebuilt) */
void AddClientToList(void *clients, uint32_t address, uint32_t index)
{
    reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t, uint32_t)>(0x00572ED0)(clients, address, index);
}

} // namespace

/* 0x57A7A0 (handler table slot 0x5C; thiscall, one stack argument (the mode); ret 4; al = 1). See the header of this file. */
bool CGameHost::OnJoinRecord(const void *mode)
{
    game::CGameSettings *const settings = game::CGameSettings::Current();
    void *const engine = this->engine;

    if (reinterpret_cast<uintptr_t>(mode) == 1) {
        SJoinRecord record = {};
        record.flag = 1;
        record.engineAddress = ((uint32_t(CC_THISCALL *)(void *))VFUNC(engine, 4))(engine);
        record.version0 = GAME_VAR(uint32_t, 0x00A326B0);
        record.version1 = GAME_VAR(uint32_t, 0x00A326B4);
        record.version2 = GAME_VAR(uint32_t, 0x00A326A4);
        record.version3 = GAME_VAR(uint32_t, 0x00A326A0);
        record.version4 = GAME_VAR(uint32_t, 0x00A326A8);
        record.settings4A7 = settings->m_4a7;
        {
            msvc6::MsvcWString name;
            config::CConfigManager::CopyPlayerName(&name);
            CopyNameUnits(record.name, reinterpret_cast<const wchar_t *>(name.CStr()), 31);
            name.ReleaseShared();
        }
        SendToHostAddress(0x3F5, &record, sizeof(record), nullptr, 0, 1);
        return true;
    }

    /* the old host address (ebx) and the engine's slot 9 address: the settings take it when the host is listed */
    const uint32_t oldHost = static_cast<uint32_t>(settings->m_hostAddress);
    if (((uint32_t(CC_THISCALL *)(void *))VFUNC(engine, 9))(engine) != 0) {
        settings->m_hostAddress = static_cast<int>(((uint32_t(CC_THISCALL *)(void *))VFUNC(engine, 9))(engine));
        for (unsigned i = 0; i < 9; ++i) {
            if (static_cast<uint32_t>(settings->m_address[i]) == oldHost)
                settings->m_address[i] = static_cast<int>(((uint32_t(CC_THISCALL *)(void *))VFUNC(engine, 9))(engine));
        }
    }
    S4R_Trace("GameHost.cpp: Filling client list !!");

    /* the list: index i is the loop counter of the original (it counts every player slot, listed or not) */
    for (unsigned i = 0; i < 9; ++i) {
        if (settings->m_address[i] == 0)
            continue;
        const uint32_t localAddress = ((uint32_t(CC_THISCALL *)(void *))VFUNC(engine, 4))(engine);
        if (static_cast<uint32_t>(settings->m_address[i]) == localAddress)
            continue;
        AddClientToList(this->clients, static_cast<uint32_t>(settings->m_address[i]), i);
        const char *text = ((const char *(CC_THISCALL *)(void *, uint32_t))VFUNC(engine, 11))(
            engine, static_cast<uint32_t>(settings->m_address[i]));
        S4R_Trace("GameHost.cpp: Adding client %s to list !", text);
    }
    return true;
}

/* the hook entry of 0x57A7A0 (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CGameHost_OnJoinRecord(CGameHost *self, const void *mode)
{
    const bool result = self->OnJoinRecord(mode);
    S4R_NO_TAIL_JUMP();
    return result;
}
