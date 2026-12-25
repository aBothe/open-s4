/*
 * CGameSettings_StartSetup.cpp - 0x4F1220 (cdecl, seven stack arguments; ret 0; the SEH frame of the original has a
 * cleanup funclet (scope table at 0x617390, handler 0x6173B0) that is not reproduced: the original's normal exits release
 * the name explicitly, and no exception is expected from these calls).
 *
 * Adds the player at the next index (1-based) of the player table: its race, start x and y, colour, network address, name,
 * type and the active flag. When the address is the local one, the index becomes the local player and is traced.
 *
 * The arguments: the stack offsets of the listing were E+4 (race), E+8 (start x), E+0xC (start y), E+0x10 (colour, the record's
 * +0x14), E+0x14 (address, the record's +0x10), E+0x18 (the name, 16 bytes), E+0x28 (the player type); E = return address.
 *
 * Early exits (all return 0 and release the name when it has a buffer, the count byte before it being decremented, or the
 * block freed when the count is 0 or 0xFF): the flags ResetDone (0x7D2070) zero (then the name is freed, _Tidy(true)),
 * QueryDone (0x7D2074) set, or the count (0x7D207C) at 8 or more.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_msvcp.h"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/net/CNetGame.hpp"
#include "game/net/CGameHost.hpp"
#include "game/CGameSettings_StartSetup.hpp"

namespace game {

namespace {

using MsvcWString = msvc6::MsvcWString;
using WStringOps = msvc6::StringOps<wchar_t>;

/* the release inlined in the original (0x4F12DC, 0x4F13C2): the count byte before the buffer is decremented; a count of 0 or
 * 0xFF frees the block, which starts two bytes before the buffer. A null buffer does nothing. */
void ReleaseWide(MsvcWString *s)
{
    if (!s->ptr)
        return;
    uint8_t *count = reinterpret_cast<uint8_t *>(s->ptr) - 1;
    if (*count != 0 && *count != 0xFF)
        --*count;
    else
        msvc6::OperatorDelete(reinterpret_cast<uint8_t *>(s->ptr) - 2);
}

/* 0x4F1220: the body, with the arguments as the hook thunk reads them; returns the index or 0 */
int32_t StartSetup(int32_t race, int32_t startX, int32_t startY, int32_t colour, int32_t address, MsvcWString name,
                   int32_t playerType)
{
    if (CPlayerManager::ResetDone() == 0) {
        WStringOps::Tidy(&name, true);
        return 0;
    }
    if (CPlayerManager::QueryDone() != 0) {
        ReleaseWide(&name);
        return 0;
    }
    if (CPlayerManager::NumPlayers() >= 8) {
        ReleaseWide(&name);
        return 0;
    }

    /* the next index (1-based) becomes the count */
    const int32_t index = ++CPlayerManager::NumPlayers();

    info::CPlayerInfo &rec = CPlayerManager::Info(index);
    rec.race               = race;
    rec.field08            = static_cast<uint32_t>(startX);  /* the start x (the name of the field is not known) */
    rec.field0C            = static_cast<uint32_t>(startY);  /* the start y (the name of the field is not known) */
    rec.colour             = static_cast<uint32_t>(colour);
    rec.netAddress         = static_cast<uint32_t>(address);
    rec.name.Assign(name);
    rec.type               = playerType;
    rec.active             = 1;

    /* the local player: the address of the network's local host, or 127.0.0.1 when there is no network host with the flag */
    ::game::net::CNetGame *net = ::game::net::CNetGame::Current();
    bool                   local;
    if (net->flag0C != 0)
        local = net->host->IsLocalAddress(static_cast<unsigned>(address));
    else
        local = (static_cast<uint32_t>(address) == 0x0100007Fu);
    if (local) {
        CPlayerManager::LocalPlayer() = index;
        S4R_Trace("Created local Player with id#%d", index);
    }

    ReleaseWide(&name);
    return index;
}

} /* namespace */

} /* namespace game */

/* 0x4F1220 (cdecl, seven stack arguments; ret 0): the hook thunk of StartSetup; the index is returned in eax */
int32_t CC_CDECL S4R_CGameSettings_StartSetup(int32_t race, int32_t startX, int32_t startY, int32_t colour, int32_t address,
                                              msvc6::MsvcWString name, int32_t playerType)
{
    const int32_t r = game::StartSetup(race, startX, startY, colour, address, name, playerType);
    S4R_NO_TAIL_JUMP();
    return r;
}
