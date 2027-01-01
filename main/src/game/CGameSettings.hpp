/* game/CGameSettings.hpp - part of the rebuilt S4_Main.exe */
#pragma once

#include "game/CMapCheck.hpp"
#include "game/StartResourceLevel.hpp"
#include "game/LobbyScreenState.hpp"
#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "game/SJoiningPlayer.hpp"

/* The settings of the game to start or being played (CGameSettings.cpp, CGameType.cpp of the original; the
 * object CGameSettings::Current()). Offsets in the comments. */
namespace game {

class CGameSettings {           /* 0x4C4 bytes */
public:
    static CGameSettings *&Current() { static CGameSettings *current{}; return current; } /* the pointer at 0x7B65C0 */
    static CGameSettings s_instance; /* the one object, 0x7B8ED0 in the exe */
    /* the AI level setting GAMESETTINGS.AILevel as last written to the config (the config variable at 0x7B8DF8) */
    static int &ConfiguredAILevel() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_AILevel); }
    /* the AI level chosen in the menus (0x7B874C); saved to ConfiguredAILevel() on leaving them */
    static int &ChosenAILevel() { static int value{}; return value; }
    /* the state flag read by StateCode (0x4CF410); not decoded further */
    static uint8_t &StateCodeFlag() { return ::game::LobbyScreenState::Instance().stateCodeFlag; }
    /* the map checksum object of the original (an object, slot 0 = checksum of the map data, slot 1 = the map file) */
    static void *MapChecksumObject() { return &CMapCheck::Instance(); }
    /* the game type a new game starts with (0x00A31B30) */
    static int &GameTypeDefault() { return ::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_NetworkTimeDelta); }
    /* L"": the empty name of a player or of the game type (the string at 0x7B76D0) */
    static const wchar_t *EmptyName() { return ::game::LobbyScreenState::Instance().emptyName; }
    /* 0x4D0EB0 (stdcall, one argument; ret 4): true when the byte n after m_2d4 equals one of the bytes 0..n-1 before it
     * (guess: a per-slot tag list; the element type is not verified) */
    static bool ByteRepeatsBefore(int n);
    /* 0x4D0E10 (thiscall in the listing, the object is not read; ret 0): fills the seven entries of m_2d4 of the current settings
     * (CGameSettings_RandomizeEntries.cpp). The name is a guess. */
    static void RandomizeEntries();
    msvc6::MsvcWString m_name;                 /* +0x000 */
    msvc6::MsvcString  m_mapFile;              /* +0x010: the map or savegame file */
    int         m_mapSize;              /* +0x020 */
    int         m_mapData24;            /* +0x024: MA_GetMapData, 1 for a savegame */
    ::game::StartResourceLevel m_startResourceLevel; /* +0x028 */
    int         m_hostAddress;          /* +0x02c: network address of the host ("Host lost! New Host is ...") */
    int         m_teamCount;            /* +0x030 */
    int         m_teamSize[9];          /* +0x034 */
    int         m_sessionPlayerCount;              /* +0x058: players of the session (the save header's player list, the random map's player count) */
    int         m_playerType[9];        /* +0x05c: 1 human, 2 / 3 computer */
    int         m_team[9];              /* +0x080 */
    int         m_address[9];           /* +0x0a4: network address */
    int         m_dbPlayerId[9];                   /* +0x0c8: the player's id in the game database (proc_delgame_player, proc_add_game_result) */
    int         m_startX[9];                       /* +0x0ec: start position, x (MA_GetPlayerData; the preview icon's column) */
    int         m_startY[9];                       /* +0x110: start position, y (the preview icon's row) */
    int         m_slot[9];              /* +0x134 */
    int         m_158[9];               /* +0x158 */
    int         m_race[9];              /* +0x17c */
    uint8_t     m_1a0[9];               /* +0x1a0 */
    uint8_t     pad1a9[3];
    int         m_1ac[9];               /* +0x1ac */
    int         m_1d0[9];               /* +0x1d0 */
    int         m_aiSinceTick[9];                  /* +0x1f4: the tick at which the player was handed to the AI (CGameHost::DropPlayer), -1 none */
    uint8_t     addOnFlags, pad219[3];  /* +0x218: the add-on flags (IsTrojan is or-ed in; copied to AddOnFlags::Bits()) */
    int         m_21c[9];               /* +0x21c */
    uint8_t     m_isComputerSlot[9];    /* +0x240: a computer player of the map */
    uint8_t     m_249, pad24a[2];       /* +0x249 */
    int         m_mapId;                /* +0x24c: MA_OpenMapFile */
    int         m_mapChecksum;          /* +0x250 */
    int         openSlotCount;          /* +0x254: slots not yet taken by a player (ClaimSlot goes down, the release goes up) */
    int         m_258[9];               /* +0x258 */
    int         timeDelayMs;            /* +0x27c: the trace "Time Delay: %d ms" at the end of a game; divided by 71 for the network tick */
    msvc6::MsvcString  m_280;                  /* +0x280 */
    int         m_gameMode;             /* +0x290: 3 campaign */
    uint8_t     m_isSavegame, pad295[3]; /* +0x294: a loaded save (set by the save loader) */
    int         m_298;                  /* +0x298 */
    msvc6::MsvcString  m_savePath;             /* +0x29c: the save file's path */
    uint8_t     m_isSinglePlayer, pad2ad[3]; /* +0x2ac: not multiplayer: free slots are computers (save: game mode != 2) */
    int         m_2b0;                  /* +0x2b0 */
    int         m_campaign;             /* +0x2b4 */
    int         m_mission;              /* +0x2b8: 0-based */
    uint8_t     m_2bc, pad2bd[3];       /* +0x2bc */
    int         m_2c0;                  /* +0x2c0 */
    msvc6::MsvcString  m_playerText;           /* +0x2c4: the second text of the last player of the map */
    int         m_2d4;                  /* +0x2d4 */
    uint16_t    m_2d8;                  /* +0x2d8 */
    uint8_t     m_2da, pad2db;          /* +0x2da */
    msvc6::MsvcString  m_2dc;                  /* +0x2dc */
    msvc6::MsvcString  m_2ec;                  /* +0x2ec */
    uint16_t    procedureServerPort, pad2fe; /* +0x2fc: the "ProcedureServerPort=" value of the INI */
    int         m_playerCount;          /* +0x300 */
    int         m_mapFileSize;          /* +0x304 */
    /* list flags read by the map scanner (0x4D1DF0), set by LoadMap from the player types, not from the map flags:
     * m_listAsMultiplayer = two or more humans (the Multiplayer list); m_listAsSinglePlayer = one player, or no open slot (a player after the
     * first that is neither free nor a computer is open): the Singleplayer and User lists */
    uint8_t     m_listAsMultiplayer, m_listAsSinglePlayer, pad30a[2]; /* +0x308 */
    int         m_30c;                  /* +0x30c */
    uint8_t     m_310, m_311, m_312, m_313, m_314, m_315, m_316, m_317, m_318, pad319[3]; /* +0x310 */
    int         m_setupCount;           /* +0x31c */
    msvc6::MsvcString  m_briefingText;         /* +0x320 */
    msvc6::MsvcString  m_tipsText;             /* +0x330 */
    msvc6::MsvcString  m_title;                /* +0x340 */
    msvc6::MsvcString  m_subtitle;             /* +0x350 */
    uint8_t     m_editorMap;            /* +0x360 */
    uint8_t     m_campaignMap;          /* +0x361 */
    uint8_t     m_isFreeSlot[9];        /* +0x362: a free slot of the map */
    uint8_t     m_isRandomRace[9];      /* +0x36b: random race */
    uint16_t   *m_preview;              /* +0x374: preview image (16 bit) */
    int         m_previewW, m_previewH; /* +0x378 */
    msvc6::MsvcWString m_playerName[9];        /* +0x380 */
    msvc6::MsvcWString m_playerName2[9];       /* +0x410 */
    int         m_dbGameId;                        /* +0x4a0: the game's id in the game database, -1 none */
    uint8_t     m_4a4, m_localPlayerIndex, isHost, m_4a7; /* +0x4a4; +0x4a5 the local player's index (0x4F1530), 0xFF unset; +0x4a6 this machine hosts */
    int         m_4a8;                  /* +0x4a8 */
    uint8_t     m_usePlayerName2, isLadderGame, m_4ae, m_4af, m_4b0, m_4b1, pad4b2[2]; /* +0x4ac; SetPlayerName2 stores only while +0x4ac is set */
    int         m_checksum1;            /* +0x4b4 */
    int         m_checksum2;            /* +0x4b8 */
    int         m_4bc, m_4c0;           /* +0x4bc */

    CGameSettings();
    ~CGameSettings() noexcept(false);
    void        Reset();
    bool        LoadMap(msvc6::MsvcString name, int human, int hostAddress, int preview, int checksums, int setup, int aiType,
                        int mode, int twoPlayers, int notTwo);
    bool        CheckMap(const msvc6::MsvcString &name, int checksum);
    /* 0x4EE380 (thiscall, one argument: the map name; ret 4): the map part of LoadMap (CGameSettings.cpp) */
    void        ReadMapFileChecksum(const msvc6::MsvcString &name);
    int         CountHumans() const;
    msvc6::MsvcString *GetMapTitle(msvc6::MsvcString *out) const;
    void        SetPlayerName2(int player, const msvc6::MsvcWString &name);
    /* 0x578140 (thiscall, two stack arguments: the result, the player index; ret 8; eax = the result): a copy of the second name
     * m_playerName2[index] when m_usePlayerName2 is set, else an empty string. The result's allocator byte is 0 on the empty
     * path (the listing copies it from the temporary's allocator byte; nothing reads it). See CGameSettings.cpp. */
    msvc6::MsvcWString *CopyPlayerName2(msvc6::MsvcWString *out, int index) const;
    uint8_t     Get4A7() const;         /* 0x578CF0: m_4a7 */
    void        ApplyMapCheckResult(int human); /* 0x4F02C0: thiscall, one stack argument; ret 4 */

    /* 0x4F1530 (cdecl, no arguments; ret 0; the signed byte in al): the index of the local player in the settings' slots
     * (m_address), -1 when there is no session or no settings, or more than 8 players. A slot counts as the local one when
     * the session's host says so (its flag at +0xC set) or when its address is 127.0.0.1. 0 when no slot matches. */
    static int8_t FindLocalPlayerIndex();
    /* 0x4CF410 (cdecl, no arguments; ret 0; the byte in al): the state code of the settings, read by the lobby's Run. Uses the
     * global settings; the flag at 0x7B76C3 is not decoded further. */
    static uint8_t StateCode();
    /* 0x4CEDA0 (cdecl, two stack arguments: the result and the player slot; ret 0; eax = the result): a copy of the AI player's
     * name in the table g_aiNamesW (9 names), the copy made by the library's assign (see the cpp). */
    static msvc6::MsvcWString *AIPlayerName(msvc6::MsvcWString *out, int index);
    /* m_race value of a player whose race is still to be drawn */
    static constexpr int kRaceRandom = 5;
    /* replaces every random race of the current settings by a real one (the loop of 0x4CE490) */
    static void ResolveRandomRaces();
    /* 0x4E54D0 (cdecl, one stack argument (the team); ret 0; eax = the settings pointer, as the original leaves it): every slot i
     * below m_playerCount whose team (m_team, the array at +0x80) is above the argument gets one less. The renumbering's meaning
     * is a guess (team slots after a removed one). */
    static CGameSettings *DecrementTeamsAbove(int32_t team);
    /* 0x4E5510 (cdecl, two stack arguments (the count n, the int array); ret 0; eax = the loop counter: the slot count, 0 when it
     * is not above zero): zeroes n + 1 dwords of the array, then sets marks[m_team[i]] = 1 for every slot i below m_playerCount
     * (which teams are in use; a guess). */
    static int32_t MarkTeams(int32_t teamCount, int32_t *marks);
    /* 0x57D020 (cdecl, two stack arguments (the address, the slot); ret 0; always returns true): the slot whose address (m_address)
     * equals the argument is taken: m_1a0 of it is 1, openSlotCount goes down by one, m_1ac is 6, m_playerType is 1 and m_isFreeSlot is 1.
     * The slot is the given one, or, when it is -1, the first slot below m_playerCount with that address. Names are guesses. */
    static bool ClaimSlot(int32_t address, int32_t slot);
    /* 0x57CD20 (cdecl, two stack arguments (the player, the slot); ret 0; al = 1 when seated): the player takes the given slot, or
     * with -1 the first slot below m_playerCount that accepts it; its name, address and state are stored, the slot number (m_slot)
     * is moved on until it is unique, and the lobby is redrawn. With no slot the trace "LanLobby: Player %s could not be
     * connected" is written and the result is false. The name is a guess. */
    static bool SeatJoiningPlayer(const SJoiningPlayer *player, int32_t slot);
    /* 0x57B330 (stdcall, one stack argument (the address); ret 4; eax = the first slot i below 8 whose address (m_address) equals the
     * argument, 0 when none). Names are guesses. */
    static int32_t FindAddressSlot(int32_t address);
    /* 0x57BC20 (stdcall, one stack argument (the slot); ret 4; al = 1 when no other slot below m_playerCount has the same m_slot value
     * (+0x134) as the slot and a clear m_1a0 byte; 0 otherwise). Names are guesses. */
    static bool SlotTeamIsUnique(int32_t slot);
};
}
static_assert(sizeof(game::CGameSettings) == 0x4C4, "game::CGameSettings");
static_assert(__builtin_offsetof(game::CGameSettings, m_playerCount) == 0x300, "game::CGameSettings");
static_assert(__builtin_offsetof(game::CGameSettings, m_briefingText) == 0x320, "game::CGameSettings");
static_assert(__builtin_offsetof(game::CGameSettings, m_playerName) == 0x380, "game::CGameSettings");
static_assert(__builtin_offsetof(game::CGameSettings, m_dbGameId) == 0x4A0, "game::CGameSettings");
static_assert(__builtin_offsetof(game::CGameSettings, m_4a7) == 0x4A7, "game::CGameSettings");
static_assert(__builtin_offsetof(game::CGameSettings, addOnFlags) == 0x218, "game::CGameSettings::addOnFlags");
static_assert(__builtin_offsetof(game::CGameSettings, openSlotCount) == 0x254, "game::CGameSettings::openSlotCount");
static_assert(__builtin_offsetof(game::CGameSettings, timeDelayMs) == 0x27C, "game::CGameSettings::timeDelayMs");
static_assert(__builtin_offsetof(game::CGameSettings, procedureServerPort) == 0x2FC, "game::CGameSettings::procedureServerPort");
static_assert(__builtin_offsetof(game::CGameSettings, isHost) == 0x4A6, "game::CGameSettings::isHost");
static_assert(__builtin_offsetof(game::CGameSettings, isLadderGame) == 0x4AD, "game::CGameSettings::isLadderGame");

/* hook targets */
extern "C" {
game::CGameSettings *CC_THISCALL S4R_CGameSettings_ctor(game::CGameSettings *self);
void        CC_THISCALL S4R_CGameSettings_dtor(game::CGameSettings *self);
void        CC_THISCALL S4R_CGameSettings_Reset(game::CGameSettings *self);
bool        CC_THISCALL S4R_CGameSettings_CheckMap(game::CGameSettings *self, const msvc6::MsvcString *name, int checksum);
void        CC_THISCALL S4R_CGameSettings_ReadMapFileChecksum(game::CGameSettings *self, const msvc6::MsvcString *name); /* 0x4EE380 (ret 4) */
bool        CC_THISCALL S4R_CGameSettings_LoadMap(game::CGameSettings *self, msvc6::MsvcString name, int human, int hostAddress, int preview,
                                                  int checksums, int setup, int aiType, int mode, int twoPlayers, int notTwo);
int         CC_THISCALL S4R_CGameSettings_CountHumans(game::CGameSettings *self);
msvc6::MsvcString *CC_THISCALL S4R_CGameSettings_GetMapTitle(game::CGameSettings *self, msvc6::MsvcString *out);
void        CC_THISCALL S4R_CGameSettings_SetPlayerName2(game::CGameSettings *self, int player, const msvc6::MsvcWString *name);
msvc6::MsvcWString *CC_THISCALL S4R_CGameSettings_CopyPlayerName2(game::CGameSettings *self, msvc6::MsvcWString *out, int index); /* 0x578140 (ret 8) */
uint8_t     CC_THISCALL S4R_CGameSettings_Get4A7(game::CGameSettings *self);
void        CC_THISCALL S4R_CGameSettings_ApplyMapCheckResult(game::CGameSettings *self, int human); /* 0x4F02C0 */
int8_t      CC_CDECL S4R_CGameSettings_FindLocalPlayerIndex(void); /* 0x4F1530 */
uint8_t     CC_CDECL S4R_CGameSettings_StateCode(void);            /* 0x4CF410 */
msvc6::MsvcWString *CC_CDECL S4R_CGameSettings_AIPlayerName(msvc6::MsvcWString *out, int index); /* 0x4CEDA0 */
game::CGameSettings *CC_CDECL S4R_CGameSettings_DecrementTeamsAbove(int32_t team); /* 0x4E54D0 */
int32_t     CC_CDECL S4R_CGameSettings_MarkTeams(int32_t teamCount, int32_t *marks); /* 0x4E5510 */
bool        CC_CDECL S4R_CGameSettings_ClaimSlot(int32_t address, int32_t slot);     /* 0x57D020 (ret 0) */
bool        CC_CDECL S4R_CGameSettings_SeatJoiningPlayer(const game::SJoiningPlayer *player, int32_t slot); /* 0x57CD20 (ret 0) */
bool        CC_STDCALL S4R_CGameSettings_ByteRepeatsBefore(int n);                    /* 0x4D0EB0 (stdcall; ret 4) */
void        CC_THISCALL S4R_CGameSettings_RandomizeEntries(game::CGameSettings *self); /* 0x4D0E10 (thiscall; ret 0) */
int32_t     CC_STDCALL S4R_CGameSettings_FindAddressSlot(int32_t address);            /* 0x57B330 (stdcall; ret 4) */
bool        CC_STDCALL S4R_CGameSettings_SlotTeamIsUnique(int32_t slot);              /* 0x57BC20 (stdcall; ret 4) */
void        CC_CDECL S4R_CGameSettings_SetupPlayers_4E5390(void);                     /* 0x4E5390 (cdecl, no arguments; ret 0; CGameSettings_SetupPlayers.cpp) */
}

void  CC_THISCALL S4R_RandomizeRaces(void *self);                                             /* 0x4ce490 */
extern "C" bool        CC_CDECL S4R_ShowHtml(msvc6::MsvcString file, msvc6::MsvcString params);                        /* 0x4ed430 */
extern "C" msvc6::MsvcString *CC_CDECL S4R_FileTitle(msvc6::MsvcString *out, const msvc6::MsvcString *path);                  /* 0x4efdf0 */
