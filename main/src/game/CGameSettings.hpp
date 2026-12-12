/* game/CGameSettings.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMESETTINGS_HPP
#define S4R_CGAMESETTINGS_HPP

#include "msvc6.h"

/* The settings of the game to start or being played (CGameSettings.cpp, CGameType.cpp of the original; the
 * object at g_gameSettings). Offsets in the comments; most other code still reads it through GS_INT. */
namespace game {

/* The bits of the map flags (the third value of MA_GetMapData, read in CGameSettings::LoadMap). Each one is named
 * after the field it sets; the meaning of the bit is known only where the field's use is known. The test maps have
 * the flags 0. */
enum MapFlag : unsigned {
    MAP_FLAG_316        = 0x001, /* m_316 (only with a map data value of 1) */
    MAP_FLAG_317        = 0x002, /* m_317 */
    MAP_FLAG_318        = 0x004, /* m_318 (inverted; only with a map data value of 1) */
    MAP_FLAG_NO_PREVIEW = 0x008, /* m_315 is the inverse: the preview of the map is not made when set */
    MAP_FLAG_310        = 0x010, /* m_310 (only when the map has more than one team) */
    MAP_FLAG_311        = 0x020, /* m_311 (only when the map has more than one team) */
    MAP_FLAG_4AF        = 0x040, /* m_4af (overwrites map property 2, see LoadMap) */
    MAP_FLAG_80         = 0x080, /* not named: with mode 8 or this bit, m_30c is 1 */
    MAP_FLAG_4B0        = 0x100, /* m_4b0 (the savegame header keeps it in bit 20) */
    MAP_FLAG_4B1        = 0x200, /* m_4b1 (the savegame header keeps it in bit 21) */
};

class CGameSettings {           /* 0x4C4 bytes */
public:
    static CGameSettings *&Current() { return GAME_VAR(CGameSettings *, 0x007B65C0); } /* the pointer at 0x7B65C0 (g_gameSettings) */
    msvc6::MsvcWString m_name;                 /* +0x000 */
    msvc6::MsvcString  m_mapFile;              /* +0x010: the map or savegame file */
    int         m_mapSize;              /* +0x020 */
    int         m_mapData24;            /* +0x024: MA_GetMapData, 1 for a savegame */
    int         m_mapData28;            /* +0x028 */
    int         m_arg2c;                /* +0x02c */
    int         m_teamCount;            /* +0x030 */
    int         m_teamSize[9];          /* +0x034 */
    int         m_058;                  /* +0x058 */
    int         m_playerType[9];        /* +0x05c: 1 human, 2 / 3 computer */
    int         m_team[9];              /* +0x080 */
    int         m_address[9];           /* +0x0a4: network address */
    int         m_0c8[9];               /* +0x0c8 */
    int         m_0ec[9];               /* +0x0ec */
    int         m_110[9];               /* +0x110 */
    int         m_slot[9];              /* +0x134 */
    int         m_158[9];               /* +0x158 */
    int         m_race[9];              /* +0x17c */
    uint8_t     m_1a0[9];               /* +0x1a0 */
    uint8_t     pad1a9[3];
    int         m_1ac[9];               /* +0x1ac */
    int         m_1d0[9];               /* +0x1d0 */
    int         m_1f4[9];               /* +0x1f4 */
    uint8_t     m_218, pad219[3];       /* +0x218 */
    int         m_21c[9];               /* +0x21c */
    uint8_t     m_isComputerSlot[9];    /* +0x240: a computer player of the map */
    uint8_t     m_249, pad24a[2];       /* +0x249 */
    int         m_mapId;                /* +0x24c: MA_OpenMapFile */
    int         m_mapChecksum;          /* +0x250 */
    int         m_254;                  /* +0x254 */
    int         m_258[9];               /* +0x258 */
    int         m_27c;                  /* +0x27c */
    msvc6::MsvcString  m_280;                  /* +0x280 */
    int         m_gameMode;             /* +0x290: 3 campaign */
    uint8_t     m_294, pad295[3];       /* +0x294 */
    int         m_298;                  /* +0x298 */
    msvc6::MsvcString  m_29c;                  /* +0x29c */
    uint8_t     m_2ac, pad2ad[3];       /* +0x2ac: with a human player */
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
    uint16_t    m_2fc, pad2fe;          /* +0x2fc */
    int         m_playerCount;          /* +0x300 */
    int         m_mapFileSize;          /* +0x304 */
    /* list flags read by the map scanner (0x4D1DF0), set by LoadMap from the player types, not from the map flags:
     * m_308 = two or more humans (the Multiplayer list); m_309 = one player, or no open slot (a player after the
     * first that is neither free nor a computer is open): the Singleplayer and User lists */
    uint8_t     m_308, m_309, pad30a[2];/* +0x308 */
    int         m_30c;                  /* +0x30c */
    uint8_t     m_310, m_311, m_312, m_313, m_314, m_315, m_316, m_317, m_318, pad319[3]; /* +0x310 */
    int         m_setupCount;           /* +0x31c */
    msvc6::MsvcString  m_briefingText;         /* +0x320 */
    msvc6::MsvcString  m_tipsText;             /* +0x330 */
    msvc6::MsvcString  m_title;                /* +0x340 */
    msvc6::MsvcString  m_subtitle;             /* +0x350 */
    uint8_t     m_editorMap;            /* +0x360 */
    uint8_t     m_campaignMap;          /* +0x361 */
    uint8_t     m_362[9];               /* +0x362: a free slot of the map */
    uint8_t     m_36b[9];               /* +0x36b: random race */
    uint16_t   *m_preview;              /* +0x374: preview image (16 bit) */
    int         m_previewW, m_previewH; /* +0x378 */
    msvc6::MsvcWString m_playerName[9];        /* +0x380 */
    msvc6::MsvcWString m_playerName2[9];       /* +0x410 */
    int         m_4a0;                  /* +0x4a0 */
    uint8_t     m_4a4, m_4a5, m_4a6, m_4a7; /* +0x4a4 */
    int         m_4a8;                  /* +0x4a8 */
    uint8_t     m_4ac, m_4ad, m_4ae, m_4af, m_4b0, m_4b1, pad4b2[2]; /* +0x4ac */
    int         m_checksum1;            /* +0x4b4 */
    int         m_checksum2;            /* +0x4b8 */
    int         m_4bc, m_4c0;           /* +0x4bc */

    CGameSettings();
    ~CGameSettings();
    void        Reset();
    bool        LoadMap(msvc6::MsvcString name, int human, int arg2c, int preview, int checksums, int setup, int aiType,
                        int mode, int twoPlayers, int notTwo);
    bool        CheckMap(const msvc6::MsvcString &name, int checksum);
    int         CountHumans() const;
    msvc6::MsvcString *GetMapTitle(msvc6::MsvcString *out) const;
    void        SetPlayerName2(int player, const msvc6::MsvcWString &name);
};
}
static_assert(sizeof(game::CGameSettings) == 0x4C4, "game::CGameSettings");
static_assert(__builtin_offsetof(game::CGameSettings, m_playerCount) == 0x300, "game::CGameSettings");
static_assert(__builtin_offsetof(game::CGameSettings, m_briefingText) == 0x320, "game::CGameSettings");
static_assert(__builtin_offsetof(game::CGameSettings, m_playerName) == 0x380, "game::CGameSettings");
static_assert(__builtin_offsetof(game::CGameSettings, m_4a0) == 0x4A0, "game::CGameSettings");

/* hook targets */
extern "C" {
game::CGameSettings *CC_THISCALL S4R_CGameSettings_ctor(game::CGameSettings *self);
void        CC_THISCALL S4R_CGameSettings_dtor(game::CGameSettings *self);
void        CC_THISCALL S4R_CGameSettings_Reset(game::CGameSettings *self);
bool        CC_THISCALL S4R_CGameSettings_CheckMap(game::CGameSettings *self, const msvc6::MsvcString *name, int checksum);
bool        CC_THISCALL S4R_CGameSettings_LoadMap(game::CGameSettings *self, msvc6::MsvcString name, int human, int arg2c, int preview,
                                                  int checksums, int setup, int aiType, int mode, int twoPlayers, int notTwo);
int         CC_THISCALL S4R_CGameSettings_CountHumans(game::CGameSettings *self);
msvc6::MsvcString *CC_THISCALL S4R_CGameSettings_GetMapTitle(game::CGameSettings *self, msvc6::MsvcString *out);
void        CC_THISCALL S4R_CGameSettings_SetPlayerName2(game::CGameSettings *self, int player, const msvc6::MsvcWString *name);
}

#endif
