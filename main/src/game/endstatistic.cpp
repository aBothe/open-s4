/*
 * endstatistic.cpp - CStatistic (0x795938) and CEndStatistic (0x789C40, "g_statHistory")
 *
 * CEndStatistic keeps the statistics of the game that has just ended for the end statistic screens
 * (CStateEndStatistic, CStateEcoStatistic): CStateGame::OnGameEnd marks the end and stores a copy of the
 * running game's statistics. Its static initializer (0x4A4040) and atexit destructor (0x4A4070) stay
 * original; they call the constructor and destructor rebuilt here.
 */
#include "s4.h"

#define g_numPlayers GAME_VAR(int, 0x007D207C)
#define g_playerTeam(p) GAME_VAR(int, 0x008076DC + 4 * (p))
#define g_playerRecord(p) ((char *)(0x007D19B4 + 0x30 * (p))) /* +0: race, +0x10: colour, +0x14: name (wstring) */

static_assert(sizeof(CStatistic) == 0x9A70, "CStatistic layout");
static_assert(offsetof(CEndStatistic, hasGameInfo) == 0x9A70, "CEndStatistic layout");
static_assert(offsetof(CEndStatistic, mapName) == 0x9A78, "CEndStatistic layout");
static_assert(offsetof(CEndStatistic, names) == 0x9A88, "CEndStatistic layout");
static_assert(offsetof(CEndStatistic, numPlayers) == 0x9B18, "CEndStatistic layout");
static_assert(offsetof(CEndStatistic, race) == 0x9B20, "CEndStatistic layout");
static_assert(offsetof(CEndStatistic, team) == 0x9B68, "CEndStatistic layout");

/* __vec_ctor / __vec_dtor of the game's CRT (stdcall, they pop their arguments) */
#define game_vec_ctor ((void (CC_STDCALL *)(void *, unsigned, int, void *, void *))0x005B03B6)
#define game_vec_dtor ((void (CC_STDCALL *)(void *, unsigned, int, void *))0x005B0286)
#define IAT_WString_ctor IAT_PTR(0x005C139C) /* std::wstring default constructor */
#define IAT_WString_dtor IAT_PTR(0x005C1410)

/* ------------------------------------------------------------------------ */
/* CStatistic                                                                */
/* ------------------------------------------------------------------------ */

/* 0x4B8D00 */
CStatistic *CStatistic::Construct()
{
    vtable = (const void *)0x005D7D1C;
    Reset();
    return this;
}

/* 0x4B8D20 */
void CStatistic::Reset()
{
    __builtin_memset(data, 0, sizeof data);
    tail = 0;
}

/* 0x4BA180 (ret 4): the source is brought up to date first (CStatistic::Update, gamerun.cpp) */
void CStatistic::Assign(CStatistic *src)
{
    S4R_Statistic_Update((char *)src);
    __builtin_memcpy(data, src->data, sizeof data);
    tail = src->tail;
}

/* 0x4BA860 */
#define g_startValuesCopied GAME_VAR(uint8_t, 0x0079F3C4)
void CStatistic::CopyStartValues()
{
    if (g_startValuesCopied)
        return;
    g_startValuesCopied = 1;
    for (int p = 0; p < 9; p++) {
        char *dst = (char *)this + 0x107C + p * 0x1128;
        __builtin_memcpy(dst, dst - 0x674, 0x2B * 4);
    }
}
void CC_THISCALL S4R_CStatistic_CopyStartValues(CStatistic *self) { self->CopyStartValues(); }

CStatistic *CC_THISCALL S4R_CStatistic_Construct(CStatistic *self) { return self->Construct(); }
void CC_THISCALL S4R_CStatistic_Reset(CStatistic *self) { self->Reset(); }
void CC_THISCALL S4R_CStatistic_Assign(CStatistic *self, CStatistic *src) { self->Assign(src); }

/* ------------------------------------------------------------------------ */
/* std::wstring helpers                                                      */
/* ------------------------------------------------------------------------ */

/* 0x4A4550: char_traits<unsigned short>::move */
void CC_CDECL S4R_WMove(uint16_t *dst, const uint16_t *src, unsigned n)
{
    if (src < dst && dst < src + n) {
        const uint16_t *s = src + n;
        uint16_t       *d = dst + n;
        while (n--)
            *--d = *--s;
    } else {
        while (n--)
            *dst++ = *src++;
    }
}

/* a copy of src as the original builds it inline: the allocator byte, then assign(src, 0, npos) */
static MsvcWString *CopyWString(MsvcWString *out, const MsvcWString *src)
{
    out->allocator = src->allocator;
    out->ptr       = NULL;
    out->len       = 0;
    out->res       = 0;
    MSVCP60_WAssignStr(out, src, 0, MSVCP60_Wnpos);
    return out;
}

/* 0x4A4410 */
MsvcWString *CC_CDECL S4R_PlayerRecordName(MsvcWString *out, int player)
{
    return CopyWString(out, (const MsvcWString *)(g_playerRecord(player) + 0x14));
}

/* ------------------------------------------------------------------------ */
/* CEndStatistic                                                             */
/* ------------------------------------------------------------------------ */

/* 0x4A4110. bug of the original kept: the string's allocator byte is copied from an uninitialised stack
   slot (the value never matters; here it is 0) */
CEndStatistic *CEndStatistic::Construct()
{
    CStatistic::Construct();
    mapName.allocator = 0;
    mapName.ptr       = NULL;
    mapName.len       = 0;
    mapName.res       = 0;
    game_vec_ctor(names, sizeof(MsvcWString), 9, IAT_WString_ctor, IAT_WString_dtor);
    vtable = (const void *)0x005D70BC;
    Clear();
    return this;
}

/* 0x4A4080 */
void CEndStatistic::Destruct()
{
    game_vec_dtor(names, sizeof(MsvcWString), 9, IAT_WString_dtor);
    MSVCP60_Tidy(&mapName, true);
    mapName.ptr = NULL;
    mapName.len = 0;
    mapName.res = 0;
}

/* 0x4A41A0 */
void CEndStatistic::Clear()
{
    CStatistic::Reset();
    gameTime   = 0;
    numPlayers = 0;
    const char *empty = (const char *)0x006829C4;
    mapName.Assign(empty, (unsigned)strlen(empty));
    hasGameInfo = 0;
    gameInfo    = 0;
    for (int p = 1; p <= 8; p++) {
        race[p]  = 0;
        color[p] = 0;
        team[p]  = 0;
    }
}

/* 0x4A4290 */
void CEndStatistic::MarkGameEnd() { numPlayers = g_numPlayers; }

/* 0x4A42A0 */
void CEndStatistic::Store(CStatistic stats)
{
    CStatistic::Assign(&stats);
    numPlayers = g_numPlayers;
    char *gameType = GAME_VAR(char *, 0x00A326C0);
    gameTime = *(int *)gameType;
    MSVCP60_AssignStr(&mapName, (const MsvcString *)(GAME_VAR(char *, 0x007B65C0) + 0x10), 0, MSVCP60_npos);
    hasGameInfo = (uint8_t)GAME_VAR(char *, 0x00A326C0)[0x34];
    if (hasGameInfo)
        gameInfo = *(int *)(GAME_VAR(char *, 0x00A326C0) + 0x38);
    for (int p = 1; p <= numPlayers; p++) {
        MsvcWString tmp;
        S4R_PlayerRecordName(&tmp, p);
        MSVCP60_WAssignStr(&names[p], &tmp, 0, MSVCP60_Wnpos);
        tmp.Free();
        race[p]  = *(int *)g_playerRecord(p);
        color[p] = *(int *)(g_playerRecord(p) + 0x10);
        team[p]  = g_playerTeam(p);
    }
}

/* 0x4A45A0 */
const char *CEndStatistic::MapName() { return mapName.ptr ? mapName.ptr : MsvcString_Nullstr; }

/* 0x4A45B0 (ret 8) */
MsvcWString *CEndStatistic::PlayerName(MsvcWString *out, int player) { return CopyWString(out, &names[player]); }

CEndStatistic *CC_THISCALL S4R_CEndStatistic_Construct(CEndStatistic *self) { return self->Construct(); }
void CC_THISCALL S4R_CEndStatistic_Destruct(CEndStatistic *self) { self->Destruct(); }
void CC_THISCALL S4R_CEndStatistic_Clear(CEndStatistic *self) { self->Clear(); }
void CC_THISCALL S4R_CEndStatistic_MarkGameEnd(CEndStatistic *self) { self->MarkGameEnd(); }
void CC_THISCALL S4R_CEndStatistic_Store(CEndStatistic *self, CStatistic stats) { self->Store(stats); }
const char *CC_THISCALL S4R_CEndStatistic_MapName(CEndStatistic *self) { return self->MapName(); }
MsvcWString *CC_THISCALL S4R_CEndStatistic_PlayerName(CEndStatistic *self, MsvcWString *out, int player)
{
    return self->PlayerName(out, player);
}
int CC_THISCALL S4R_CEndStatistic_NumPlayers(CEndStatistic *self) { return self->NumPlayers(); }
int CC_THISCALL S4R_CEndStatistic_Race(CEndStatistic *self, int p) { return self->Race(p); }
int CC_THISCALL S4R_CEndStatistic_Color(CEndStatistic *self, int p) { return self->Color(p); }
int CC_THISCALL S4R_CEndStatistic_Team(CEndStatistic *self, int p) { return self->Team(p); }
uint8_t CC_THISCALL S4R_CEndStatistic_HasGameInfo(CEndStatistic *self) { return self->HasGameInfo(); }
int CC_THISCALL S4R_CEndStatistic_GameInfo(CEndStatistic *self) { return self->GameInfo(); }
int CC_THISCALL S4R_CEndStatistic_GameTime(CEndStatistic *self) { return self->GameTime(); }
