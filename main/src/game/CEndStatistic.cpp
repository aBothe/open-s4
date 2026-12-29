/**
 * @file CEndStatistic.cpp
 * @brief CEndStatistic (`g_statHistory`), with its base CStatistic
 * @details
 *   `CEndStatistic` (0x789C40, `g_statHistory`): the statistics of the ended game for the end statistic screens
 *   (`CStatistic.hpp`). Its base `CStatistic`'s constructor, reset and assign (0x4B8D00, 0x4B8D20, 0x4BA180).
 *   Constructor, destructor, clear, MarkGameEnd (0x4A4290), Store (0x4A42A0, by value), the player name copies (0x4A4410,
 *   0x4A45B0), the getters and the wstring move helper (0x4A4550). The static initializer and atexit glue
 *   (0x4A4040-0x4A4070) stay original.
 *   Checked: the end statistic screen after Esc / quit in Romans 1 is identical to the original's (names, races,
 *   colours, map name, play time).
 */

/*
 * CEndStatistic.cpp - CEndStatistic (0x789C40, "g_statHistory")
 *
 * CEndStatistic keeps the statistics of the game that has just ended for the end statistic screens
 * (CStateEndStatistic, CStateEcoStatistic): CStateGame::OnGameEnd marks the end and stores a copy of the
 * running game's statistics. Its static initializer (0x4A4040) and atexit destructor (0x4A4070) stay
 * original; they call the constructor and destructor rebuilt here.
 */
#include "s4.h"
#include "msvc6_msvcp.h"
#include "msvc6_ehvec.h"
#include "game/CEndStatistic.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameType.hpp"
#include "game/CPlayerManager.hpp"
#include "io/stream/CMemStream.hpp"

game::CEndStatistic game::CEndStatistic::s_instance;

#define STREAM_READ(stream, buf, count) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->Read((buf), (count)))
#define STREAM_READ_INDEX(stream, min, max) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->ReadIndex((min), (max)))
#define STREAM_READ_DWORD_EXPECT(stream, value) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->ReadDwordExpect((value)))
#define STREAM_WRITE(stream, buf, count) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteBytes((buf), (count)))
#define STREAM_WRITE_DWORD(stream, value) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteDword((value)))
#define STREAM_WRITE_TAG(stream, tag) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteTag((tag)))
using game::CEndStatistic;
using game::statistics::CStatistic;
using game::CGameSettings;
using game::CGameType;


static_assert(offsetof(CEndStatistic, hasGameInfo) == 0x9A70, "CEndStatistic layout");
static_assert(sizeof(CEndStatistic) == 0x9B8C, "CEndStatistic size");
static_assert(offsetof(CEndStatistic, mapName) == 0x9A78, "CEndStatistic layout");
static_assert(offsetof(CEndStatistic, names) == 0x9A88, "CEndStatistic layout");
static_assert(offsetof(CEndStatistic, numPlayers) == 0x9B18, "CEndStatistic layout");
static_assert(offsetof(CEndStatistic, race) == 0x9B20, "CEndStatistic layout");
static_assert(offsetof(CEndStatistic, team) == 0x9B68, "CEndStatistic layout");

/* __vec_ctor / __vec_dtor of the game's CRT (stdcall, they pop their arguments) */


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
static msvc6::MsvcWString *CopyWString(msvc6::MsvcWString *out, const msvc6::MsvcWString *src)
{
    out->allocator = src->allocator;
    out->ptr       = NULL;
    out->len       = 0;
    out->res       = 0;
    MSVCP60_WAssignStr(out, src, 0, MSVCP60_Wnpos);
    return out;
}

/* 0x4A4410 */
msvc6::MsvcWString *CC_CDECL S4R_PlayerRecordName(msvc6::MsvcWString *out, int player)
{
    return CopyWString(out, &game::CPlayerManager::Info(player).name);
}

/* ------------------------------------------------------------------------ */
/* CEndStatistic                                                             */
/* ------------------------------------------------------------------------ */

/* 0x4A4110. bug of the original kept: the string's allocator byte is copied from an uninitialised stack
   slot (the value never matters; here it is 0) */
CEndStatistic *CEndStatistic::Construct()
{
    game::statistics::CStatistic::Construct();
    mapName.allocator = 0;
    mapName.ptr       = NULL;
    mapName.len       = 0;
    mapName.res       = 0;
    S4R_EhVectorConstructorIterator(names, sizeof(msvc6::MsvcWString), 9, msvcp_wstring_ctor, msvcp_wstring_dtor);
    vtable = (const void *)0x005D70BCu;
    Clear();
    return this;
}

/* 0x4A4080 */
void CEndStatistic::Destruct()
{
    S4R_EhVectorDestructorIterator(names, sizeof(msvc6::MsvcWString), 9, msvcp_wstring_dtor);
    MSVCP60_Tidy(&mapName, true);
    mapName.ptr = NULL;
    mapName.len = 0;
    mapName.res = 0;
}

/* 0x4A41A0 */
void CEndStatistic::Clear()
{
    game::statistics::CStatistic::Reset();
    gameTime   = 0;
    numPlayers = 0;
    const char *empty = engine::IGuiEngine::EmptyText();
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
void CEndStatistic::MarkGameEnd() { numPlayers = game::CPlayerManager::NumPlayers(); }

/* 0x4A42A0 */
void CEndStatistic::Store(game::statistics::CStatistic stats)
{
    game::statistics::CStatistic::Assign(&stats);
    numPlayers = game::CPlayerManager::NumPlayers();
    char *gameType = (char *)CGameType::Current();
    gameTime = *(int *)gameType;
    MSVCP60_AssignStr(&mapName, &CGameSettings::Current()->m_mapFile, 0, MSVCP60_npos);
    hasGameInfo = (uint8_t)((char *)CGameType::Current())[0x34];
    if (hasGameInfo)
        gameInfo = *(int *)((char *)CGameType::Current() + 0x38);
    for (int p = 1; p <= numPlayers; p++) {
        msvc6::MsvcWString playerName;
        S4R_PlayerRecordName(&playerName, p);
        MSVCP60_WAssignStr(&names[p], &playerName, 0, MSVCP60_Wnpos);
        playerName.Free();
        race[p]  = game::CPlayerManager::Info(p).race;
        color[p] = static_cast<int>(game::CPlayerManager::Info(p).colour);
        team[p]  = game::CPlayerManager::Team(p);
    }
}

/* 0x4A45A0 */
const char *CEndStatistic::MapName() { return mapName.ptr ? mapName.ptr : MsvcString_Nullstr; }

/* 0x4A45B0 (ret 8) */
msvc6::MsvcWString *CEndStatistic::PlayerName(msvc6::MsvcWString *out, int player) { return CopyWString(out, &names[player]); }

CEndStatistic *CC_THISCALL S4R_CEndStatistic_Construct(CEndStatistic *self) { return self->Construct(); }
void CC_THISCALL S4R_CEndStatistic_Destruct(CEndStatistic *self) { self->Destruct(); }
void CC_THISCALL S4R_CEndStatistic_Clear(CEndStatistic *self) { self->Clear(); }
void CC_THISCALL S4R_CEndStatistic_MarkGameEnd(CEndStatistic *self) { self->MarkGameEnd(); }
void CC_THISCALL S4R_CEndStatistic_Store(CEndStatistic *self, game::statistics::CStatistic stats) { self->Store(stats); }
const char *CC_THISCALL S4R_CEndStatistic_MapName(CEndStatistic *self) { return self->MapName(); }
msvc6::MsvcWString *CC_THISCALL S4R_CEndStatistic_PlayerName(CEndStatistic *self, msvc6::MsvcWString *out, int player)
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

/* The stream calls below use the slot layout of CMemStream (see CStatisticArchive.cpp): slot 0 reads bytes (stdcall:
 * stream, buf, count), slot 3 reads a dword that must equal the value (stdcall: stream, value), slot 4 writes bytes
 * (stdcall: stream, buf, count), slot 6 writes a dword (stdcall: stream, value). Slots 1 and 5 are used as the listing
 * calls them; their meaning is not named here. */

/* 0x4B8D60 (CStatistic::Load, vtable slot 0 of CStatistic and CEndStatistic; stdcall, object and stream; ret 8). The
 * object is the first stack argument; ecx is not read. Listing: Reset (0x4B8D20); the tag 0x2D6EBB9B (slot 3); the version
 * is slot 1 (stream, 3, 4); the record size is 0x1124 when the version is 3, else slot 1 (stream, 0, 0x1128); nine reads
 * of the record size through slot 0 at this + 4 + 0x1128 * p; when the version is 4 or more, the tag 0x2D6EBBFB (slot 3). */
void CC_STDCALL S4R_CStatistic_Load(CStatistic *self, void *stream)
{
    self->Reset();
    STREAM_READ_DWORD_EXPECT(stream, 0x2D6EBB9Bu);
    uint32_t version = STREAM_READ_INDEX(stream, 3, 4);
    uint32_t recordSize;
    if (version == 3)
        recordSize = 0x1124;
    else
        recordSize = STREAM_READ_INDEX(stream, 0, 0x1128);
    char *block = reinterpret_cast<char *>(self) + 4;
    for (int p = 0; p < 9; p++) {
        STREAM_READ(stream, block, recordSize);
        block += 0x1128;
    }
    if (version >= 4)
        STREAM_READ_DWORD_EXPECT(stream, 0x2D6EBBFBu);
    S4R_NO_TAIL_JUMP();
}

/* 0x4B8DE0 (CStatistic::Save, vtable slot 1 of CStatistic and CEndStatistic; stdcall, object and stream; ret 8). Listing:
 * CStatistic::Update (0x4BA120) on the object; the tag 0x2D6EBB9B (slot 6); slot 5 (stream, 4); slot 5 (stream, 0x1128);
 * the 0x9A68 bytes at this + 4 (slot 4); the tag 0x2D6EBBFB (slot 6). */
void CC_STDCALL S4R_CStatistic_Save(CStatistic *self, void *stream)
{
    S4R_Statistic_Update(reinterpret_cast<char *>(self));
    STREAM_WRITE_TAG(stream, 0x2D6EBB9Bu);
    STREAM_WRITE_DWORD(stream, 4);
    STREAM_WRITE_DWORD(stream, 0x1128);
    STREAM_WRITE(stream, reinterpret_cast<char *>(self) + 4, 0x9A68);
    STREAM_WRITE_TAG(stream, 0x2D6EBBFBu);
    S4R_NO_TAIL_JUMP();
}
