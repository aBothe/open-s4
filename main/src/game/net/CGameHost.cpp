/**
 * @file CGameHost.cpp
 * @brief The network session: CGameHost, CNetGame, CClientList, CClient and the message stacks
 * @details
 *   Functions at 0x572D80, 0x5732F0, 0x5746C0, 0x579AB0, 0x57A0E0-0x57A2E0, 0x57B360, 0x57BC80, 0x57CA90, 0x57D720,
 *   0x57E410, 0x57E440 and 0x4CA690. CGameHost sits at *(g_pNetGame + 8), with the database report.
 *   Only the per-tick Tick (0x57A2E0) runs in a single player game. The rest (dropping players, async messages, the
 *   database report) is not exercised: it needs a multiplayer game.
 */

/*
 * CGameHost.cpp - the network session of a game: CGameHost (at *(g_pNetGame + 8)), with the database report
 * ("GameHost.cpp" of the original). Not exercised in a test: it needs a multiplayer game.
 */
#include "game/PlayerTable.hpp"
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/CGameSettings.hpp"
#include "game/CPlayerManager.hpp"
using engine::CEvn_Event;
using engine::CEvn_Logic;
using game::net::CClientList;
using game::net::CGameHost;
using game::net::CMessageStacks;
using msvc6::MsvcString;

#define g_pBBGC       GAME_VAR(void *, 0x00A31AF0) /* the game database connection, or NULL */
#define g_aiLevel     GAME_VAR(int, 0x007B8DF8)
/* the players of the running game (CStateGame_Input.cpp: PlayerInfo, 0x30 bytes from 0x7D19B8) */
#define PLAYER_ADDR(p) (*(unsigned *)(0x007D19B8 + 0x30 * (p) + 0x08))
#define PLAYER_TYPE(p) (*(int *)(0x007D19B8 + 0x30 * (p) + 0x20))
#define snprintf_      ((int (CC_CDECL *)(char *, const char *, ...))IAT_PTR(0x005C1780)) /* sprintf */

static_assert(offsetof(CGameHost, clients) == 0x10, "CGameHost layout");
static_assert(offsetof(CGameHost, engine) == 0xC4, "CGameHost layout");

/* the network engine's functions through its vtable (INetworkEngine; the slot numbers are the original's) */
#define NET_SEND(eng, addr, id, buf, size)                                                                         \
    ((void (CC_THISCALL *)(void *, unsigned, int, const void *, int, int, int))VFUNC(eng, 8))(eng, addr, id, buf, size, 1, 1)
#define NET_ADDRESS_NAME(eng, addr) ((const char *(CC_THISCALL *)(void *, unsigned))VFUNC(eng, 11))(eng, addr)
#define NET_FORGET(eng, addr)       ((void (CC_THISCALL *)(void *, unsigned))VFUNC(eng, 13))(eng, addr)
#define NET_IS_LOCAL(eng, addr)     ((bool (CC_THISCALL *)(void *, unsigned))VFUNC(eng, 15))(eng, addr)


int CGameHost::Tick2() { return stacks->Tick2(); } /* 0x57A2D0 */
int CGameHost::Tick() { return stacks->Tick(); }   /* 0x57A2E0 */

/* 0x57B360 (ret 4): without a network engine every address is the local one */
bool CGameHost::IsLocalAddress(unsigned addr)
{
    if (!engine)
        return true;
    return NET_IS_LOCAL(engine, addr);
}

/* 0x5746C0 (ret 8). bug of the original kept: the allocator byte of the result is the low byte of its own
   address (read from the argument slot) */
MsvcString *CGameHost::AddressText(MsvcString *out, unsigned addr)
{
    const char *text = engine ? NET_ADDRESS_NAME(engine, addr) : "Unknown";
    out->allocator   = (char)(uintptr_t)out;
    out->ptr         = NULL;
    out->len         = 0;
    out->res         = 0;
    out->Assign(text);
    return out;
}

/* 0x57BC80 (ret 4): report the result of the game to the game database (BBGC), then forget the connection */
bool CGameHost::SendGameResult(int value)
{
    if (!game::CGameSettings::Current()->m_4a0 || !g_pBBGC)
        return true;
    BBSupportTracePrint(1, "BBGC: Sending game result to database!");
    int  team = game::CGameSettings::Current()->m_0c8[(signed char)game::CGameSettings::Current()->m_4a5];
    char sql[0x400];
    snprintf_(sql, "{ ? = CALL proc_add_game_result( %d, %d, %d, %d, '' ) }", game::CGameSettings::Current()->m_4a0, team, team, value);
    S4R_Trace(sql); /* bug of the original kept: the statement is the trace's format */
    int  result;
    bool ok = ((bool (CC_STDCALL *)(void *, const char *, int *))VFUNC(g_pBBGC, 3))(g_pBBGC, sql, &result);
    if (!ok) {
        BBSupportTracePrint(1, "BBGC: Error for proc_add_game_result!");
        return true;
    }
    if (result)
        BBSupportTracePrintF(1, "BBGC: Error for proc_add_game_result, result: %d!", result);
    operator delete(g_pBBGC);
    g_pBBGC = NULL;
    return true;
}

/* 0x57A0E0 (ret 8): a command to the players of the mask. As host it is sent to the other human players
   (packet 0x40F: the event's first 0x20 bytes and its payload) unless a computer player sent it; the local
   player gets it as an event. */
void CGameHost::SendAsyncMessage(CEvn_Logic *ev, uint8_t mask_)
{
    unsigned mask = mask_;
    S4R_Trace("GameHost.cpp: Sending Async Msg to those Players: %x", mask);
    if (deliverAsync) {
        int senderType = PLAYER_TYPE(ev->player);
        if (senderType != 2 && senderType != 3) {
            for (int p = 1; p <= game::CPlayerManager::NumPlayers(); p++) {
                int type = PLAYER_TYPE(p);
                if (type == 2 || type == 3 || p == ::game::PlayerTable::Get().LocalPlayer() || !(mask & (1u << (p - 1))))
                    continue;
                char     buf[0x400];
                unsigned len = ev->logic1c;
                *(uint16_t *)buf = 0x40F;
                __builtin_memcpy(buf + 2, ev, 0x20);
                __builtin_memcpy(buf + 0x22, (const void *)(uintptr_t)ev->logic18, len);
                NET_SEND(engine, PLAYER_ADDR(p), 0xC21, buf, (int)(len + 0x22));
                S4R_Trace("GameHost.cpp: Delivering Async Msg to Owner %d!", p);
            }
        }
    }
    if (mask & (1u << (::game::PlayerTable::Get().LocalPlayer() - 1))) {
        CEvn_Logic local(ev->type, ev->wParam, ev->player);
        local.lParam  = ev->lParam;
        local.logic18 = ev->logic18;
        local.logic1c = ev->logic1c;
        engine::IEventEngine::Current()->SendAMessage(local);
    }
}

/* 0x579AB0 (ret 4): the player at this network address left. The slot becomes a computer player (or a human
   again at AI level 0), the host moves to the first remaining human when it was the host, the database is
   told and the player is removed from the client list, the message stacks and the engine; event 0x39
   with the player's number follows. false when the address is the local one or not in the game. */
bool CGameHost::DropPlayer(unsigned addr)
{
    if (NET_IS_LOCAL(engine, addr))
        return false;
    unsigned count = (unsigned)game::CGameSettings::Current()->m_058;
    unsigned i     = 0;
    for (; i < count; i++)
        if ((unsigned)game::CGameSettings::Current()->m_address[i] == addr)
            break;
    if (i >= count)
        return false;
    stacks->ResetPlayer((int)i);
    stacks->SetPlayerFlag((int)i, 1);
    game::CGameSettings::Current()->m_playerType[i]  = (g_aiLevel != 0) + 2;
    game::CGameSettings::Current()->m_1f4[i] = Tick2();
    if (game::CGameSettings::Current()->m_address[i] == game::CGameSettings::Current()->m_arg2c) {
        S4R_Trace("Gamehost.cpp: Host lost -> replaced!");
        unsigned n = (unsigned)game::CGameSettings::Current()->m_058;
        for (unsigned j = 0; j < n; j++) {
            if (game::CGameSettings::Current()->m_playerType[j] != 1)
                continue;
            game::CGameSettings::Current()->m_arg2c = game::CGameSettings::Current()->m_address[j];
            S4R_Trace("GameHost.cpp: Host lost! New Host is %s", NET_ADDRESS_NAME(engine, (unsigned)game::CGameSettings::Current()->m_arg2c));
            if (NET_IS_LOCAL(engine, (unsigned)game::CGameSettings::Current()->m_arg2c)) {
                isHost = 1;
                b09    = 0;
                S4R_Trace("GameHost.cpp: We are new Host!!!");
            }
            break;
        }
    }
    if (g_pBBGC) {
        char sql[0x400];
        snprintf_(sql, "{ ? = CALL proc_delgame_player( %d, %d, -1, '' ) }", game::CGameSettings::Current()->m_4a0, game::CGameSettings::Current()->m_0c8[i]);
        int  result;
        if (!((bool (CC_STDCALL *)(void *, const char *, int *))VFUNC(g_pBBGC, 3))(g_pBBGC, sql, &result))
            BBSupportTracePrintF(1, "BBGC: Error executing of proc_delgame_player!");
        else if (result)
            BBSupportTracePrintF(1, "BBGC: Error occured during proc_delgame_player for host: %d!", result);
    }
    S4R_Trace("GameHost.cpp: Message stack index#%d set to AI in Tick %d!", (int)i, Tick2());
    if (!clients->Remove((unsigned)game::CGameSettings::Current()->m_address[i]))
        S4R_Trace("GameHost.cpp: Player index#%d could not be removed from client list!", (int)i);
    NET_FORGET(engine, (unsigned)game::CGameSettings::Current()->m_address[i]);
    int p = 1;
    for (; p <= game::CPlayerManager::NumPlayers(); p++)
        if (PLAYER_ADDR(p) == addr)
            break;
    S4R_Trace("GameHost.cpp: Dropping player index#%d", p - 1);
    CEvn_Event ev(0x39, (unsigned)p, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
    return true;
}

bool CC_THISCALL S4R_CGameHost_DropPlayer(CGameHost *self, unsigned addr) { return self->DropPlayer(addr); }
void CC_THISCALL S4R_CGameHost_SendAsyncMessage(CGameHost *self, CEvn_Logic *ev, uint8_t mask) { self->SendAsyncMessage(ev, mask); }
int CC_THISCALL S4R_CGameHost_Tick2(CGameHost *self) { return self->Tick2(); }
int CC_THISCALL S4R_CGameHost_Tick(CGameHost *self) { return self->Tick(); }
bool CC_THISCALL S4R_CGameHost_IsLocalAddress(CGameHost *self, unsigned addr) { return self->IsLocalAddress(addr); }
bool CC_THISCALL S4R_CGameHost_SendGameResult(CGameHost *self, int value) { return self->SendGameResult(value); }
MsvcString *CC_THISCALL S4R_CGameHost_AddressText(CGameHost *self, MsvcString *out, unsigned addr)
{
    return self->AddressText(out, addr);
}

/* 0x579620 - stores the stacks object at +0x14 the first time only: false when it is already set (the name follows the use) */
bool CC_THISCALL S4R_CGameHost_SetStacksOnce(CGameHost *self, CMessageStacks *stacks)
{
    if (self->stacks != NULL)
        return false;
    self->stacks = stacks;
    return true;
}

/* 0x4D3160 (cdecl, no arguments; ret 0): the AI level, the global at 0x7B8DF8 (g_aiLevel); the value is the eax result */
int CGameHost::AILevel()
{
    return g_aiLevel;
}

int CC_CDECL S4R_CGameHost_AILevel()
{
    const int level = game::net::CGameHost::AILevel();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return level;
}
