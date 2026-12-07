/*
 * gamehost.cpp - the network session of a game: CGameHost (at *(g_pNetGame + 8)), CNetGame (g_pNetGame) and
 * the clients, message stacks and database report they use ("GameHost.cpp" of the original)
 *
 * Not exercised in a test: they need a multiplayer game (a second machine or a lobby).
 */
#include "s4.h"

#define g_numPlayers  GAME_VAR(int, 0x007D207C)
#define g_localPlayer GAME_VAR(int, 0x007D2080)
#define g_pSettings   GAME_VAR(char *, 0x007B65C0) /* the CGameSettings of the game */
#define g_pBBGC       GAME_VAR(void *, 0x00A31AF0) /* the game database connection, or NULL */
#define g_aiLevel     GAME_VAR(int, 0x007B8DF8)
/* the players of the running game (gameinput.cpp: PlayerInfo, 0x30 bytes from 0x7D19B8) */
#define PLAYER_ADDR(p) (*(unsigned *)(0x007D19B8 + 0x30 * (p) + 0x08))
#define PLAYER_TYPE(p) (*(int *)(0x007D19B8 + 0x30 * (p) + 0x20))
#define GS_I(off)      (*(int *)(g_pSettings + (off)))
#define snprintf_      ((int (CC_CDECL *)(char *, const char *, ...))IAT_PTR(0x005C1780)) /* sprintf */

static_assert(sizeof(CClient) == 0x20, "CClient");
static_assert(offsetof(CGameHost, clients) == 0x10, "CGameHost layout");
static_assert(offsetof(CGameHost, engine) == 0xC4, "CGameHost layout");

/* the network engine's functions through its vtable (INetworkEngine; the slot numbers are the original's) */
#define NET_SEND(eng, addr, id, buf, size)                                                                         \
    ((void (CC_THISCALL *)(void *, unsigned, int, const void *, int, int, int))VFUNC(eng, 8))(eng, addr, id, buf, size, 1, 1)
#define NET_ADDRESS_NAME(eng, addr) ((const char *(CC_THISCALL *)(void *, unsigned))VFUNC(eng, 11))(eng, addr)
#define NET_FORGET(eng, addr)       ((void (CC_THISCALL *)(void *, unsigned))VFUNC(eng, 13))(eng, addr)
#define NET_IS_LOCAL(eng, addr)     ((bool (CC_THISCALL *)(void *, unsigned))VFUNC(eng, 15))(eng, addr)

/* ------------------------------------------------------------------------ */
/* message stacks                                                            */
/* ------------------------------------------------------------------------ */

/* 0x57D720: take every node out of the list, release its object (slot 2) and delete the node */
void CMessageStack::Clear()
{
    if (count == 0)
        return;
    do {
        SMsgNode *node = head->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        ((void (CC_THISCALL *)(void *, int))node->object[2])(&node->object, 0);
        operator delete(node);
        count--;
    } while (count != 0);
}

/* 0x57E440 (ret 4) */
void CMessageStacks::ResetPlayer(int player)
{
    for (int ch = 0; ch < channels; ch++) {
        CMessageStack *s = *At(ch, player);
        s->state         = 0;
        s->Clear();
    }
}

/* 0x57E410 (ret 8) */
void CMessageStacks::SetPlayerFlag(int player, uint8_t flag)
{
    for (int ch = 0; ch < channels; ch++)
        (*At(ch, player))->flag = flag;
}

void CC_THISCALL S4R_CMessageStack_Clear(CMessageStack *self) { self->Clear(); }
void CC_THISCALL S4R_CMessageStacks_ResetPlayer(CMessageStacks *self, int player) { self->ResetPlayer(player); }
void CC_THISCALL S4R_CMessageStacks_SetPlayerFlag(CMessageStacks *self, int player, uint8_t flag) { self->SetPlayerFlag(player, flag); }

/* ------------------------------------------------------------------------ */
/* clients                                                                   */
/* ------------------------------------------------------------------------ */

/* 0x5732F0 (ret 4): remove the client with this address: the following ones move down (all but the vtable
   and the padding after +4), the last one is destroyed (virtual destructor without delete) */
bool CClientList::Remove(unsigned addr)
{
    if (!first)
        return false;
    unsigned n = (unsigned)(last - first);
    unsigned i = 0;
    for (; i < n; i++)
        if (first[i].MatchesAddress(addr))
            break;
    if (i >= n)
        return false;
    for (CClient *c = &first[i]; c + 1 != last; c++) {
        c->b04     = c[1].b04;
        c->address = c[1].address;
        c->f0c     = c[1].f0c;
        c->f10     = c[1].f10;
        c->f14     = c[1].f14;
        c->f18     = c[1].f18;
        c->f1c     = c[1].f1c;
    }
    CClient *dead = last - 1;
    ((void (CC_THISCALL *)(void *, int))dead->vtable[0])(dead, 0);
    last--;
    return true;
}

bool CC_THISCALL S4R_CClient_MatchesAddress(CClient *self, unsigned addr) { return self->MatchesAddress(addr); }
bool CC_THISCALL S4R_CClientList_Remove(CClientList *self, unsigned addr) { return self->Remove(addr); }

/* ------------------------------------------------------------------------ */
/* CGameHost                                                                 */
/* ------------------------------------------------------------------------ */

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
    if (!GS_I(0x4A0) || !g_pBBGC)
        return true;
    BBSupportTracePrint(1, "BBGC: Sending game result to database!");
    int  team = GS_I(0xC8 + 4 * (signed char)g_pSettings[0x4A5]);
    char sql[0x400];
    snprintf_(sql, "{ ? = CALL proc_add_game_result( %d, %d, %d, %d, '' ) }", GS_I(0x4A0), team, team, value);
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
            for (int p = 1; p <= g_numPlayers; p++) {
                int type = PLAYER_TYPE(p);
                if (type == 2 || type == 3 || p == g_localPlayer || !(mask & (1u << (p - 1))))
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
    if (mask & (1u << (g_localPlayer - 1))) {
        CEvn_Logic local(ev->type, ev->wParam, ev->player);
        local.lParam  = ev->lParam;
        local.logic18 = ev->logic18;
        local.logic1c = ev->logic1c;
        g_pEventEngine->SendAMessage(local);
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
    unsigned count = (unsigned)GS_I(0x58);
    unsigned i     = 0;
    for (; i < count; i++)
        if ((unsigned)GS_I(0xA4 + 4 * i) == addr)
            break;
    if (i >= count)
        return false;
    stacks->ResetPlayer((int)i);
    stacks->SetPlayerFlag((int)i, 1);
    GS_I(0x5C + 4 * i)  = (g_aiLevel != 0) + 2;
    GS_I(0x1F4 + 4 * i) = Tick2();
    if (GS_I(0xA4 + 4 * i) == GS_I(0x2C)) {
        S4R_Trace("Gamehost.cpp: Host lost -> replaced!");
        unsigned n = (unsigned)GS_I(0x58);
        for (unsigned j = 0; j < n; j++) {
            if (GS_I(0x5C + 4 * j) != 1)
                continue;
            GS_I(0x2C) = GS_I(0xA4 + 4 * j);
            S4R_Trace("GameHost.cpp: Host lost! New Host is %s", NET_ADDRESS_NAME(engine, (unsigned)GS_I(0x2C)));
            if (NET_IS_LOCAL(engine, (unsigned)GS_I(0x2C))) {
                isHost = 1;
                b09    = 0;
                S4R_Trace("GameHost.cpp: We are new Host!!!");
            }
            break;
        }
    }
    if (g_pBBGC) {
        char sql[0x400];
        snprintf_(sql, "{ ? = CALL proc_delgame_player( %d, %d, -1, '' ) }", GS_I(0x4A0), GS_I(0xC8 + 4 * i));
        int  result;
        if (!((bool (CC_STDCALL *)(void *, const char *, int *))VFUNC(g_pBBGC, 3))(g_pBBGC, sql, &result))
            BBSupportTracePrintF(1, "BBGC: Error executing of proc_delgame_player!");
        else if (result)
            BBSupportTracePrintF(1, "BBGC: Error occured during proc_delgame_player for host: %d!", result);
    }
    S4R_Trace("GameHost.cpp: Message stack index#%d set to AI in Tick %d!", (int)i, Tick2());
    if (!clients->Remove((unsigned)GS_I(0xA4 + 4 * i)))
        S4R_Trace("GameHost.cpp: Player index#%d could not be removed from client list!", (int)i);
    NET_FORGET(engine, (unsigned)GS_I(0xA4 + 4 * i));
    int p = 1;
    for (; p <= g_numPlayers; p++)
        if (PLAYER_ADDR(p) == addr)
            break;
    S4R_Trace("GameHost.cpp: Dropping player index#%d", p - 1);
    CEvn_Event ev(0x39, (unsigned)p, 0);
    g_pEventEngine->SendAMessage(ev);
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

/* ------------------------------------------------------------------------ */
/* CNetGame                                                                  */
/* ------------------------------------------------------------------------ */

/* 0x4CA690 (ret 8) */
MsvcString *CNetGame::AddressText(MsvcString *out, unsigned addr) { return host->AddressText(out, addr); }

/* 0x57CA90 (ret 8): the event goes to the host as a network event (the vtable 0x603F70 of CNet_Event) */
void CNetGame::SendTo(CEvn_Event *ev, uint8_t mask)
{
    CEvn_Logic *src = (CEvn_Logic *)ev;
    CEvn_Logic  net(src->type, src->wParam, src->player);
    net.lParam  = src->lParam;
    net.extra   = src->extra; /* copied, not taken from the event engine as a new event does */
    net.logic18 = src->logic18;
    net.logic1c = src->logic1c;
    net.vtable  = (const void *)0x00603F70;
    host->SendAsyncMessage(&net, mask);
}

MsvcString *CC_THISCALL S4R_CNetGame_AddressText(CNetGame *self, MsvcString *out, unsigned addr) { return self->AddressText(out, addr); }
void CC_THISCALL S4R_CNetGame_SendTo(CNetGame *self, CEvn_Event *ev, uint8_t mask) { self->SendTo(ev, mask); }
