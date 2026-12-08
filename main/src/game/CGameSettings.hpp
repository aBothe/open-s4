/* game/CGameSettings.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMESETTINGS_HPP
#define S4R_CGAMESETTINGS_HPP

#include "msvc6.h"

/* The settings of the game to start or being played (CGameSettings.cpp, CGameType.cpp of the original; the
 * object at g_gameSettings). Offsets in the comments; most other code still reads it through GS_INT. */
namespace game {
class CGameSettings {           /* 0x4C4 bytes */
public:
    MsvcWString m_name;                 /* +0x000 */
    MsvcString  m_mapFile;              /* +0x010: the map or savegame file */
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
    MsvcString  m_280;                  /* +0x280 */
    int         m_gameMode;             /* +0x290: 3 campaign */
    uint8_t     m_294, pad295[3];       /* +0x294 */
    int         m_298;                  /* +0x298 */
    MsvcString  m_29c;                  /* +0x29c */
    uint8_t     m_2ac, pad2ad[3];       /* +0x2ac: with a human player */
    int         m_2b0;                  /* +0x2b0 */
    int         m_campaign;             /* +0x2b4 */
    int         m_mission;              /* +0x2b8: 0-based */
    uint8_t     m_2bc, pad2bd[3];       /* +0x2bc */
    int         m_2c0;                  /* +0x2c0 */
    MsvcString  m_playerText;           /* +0x2c4: the second text of the last player of the map */
    int         m_2d4;                  /* +0x2d4 */
    uint16_t    m_2d8;                  /* +0x2d8 */
    uint8_t     m_2da, pad2db;          /* +0x2da */
    MsvcString  m_2dc;                  /* +0x2dc */
    MsvcString  m_2ec;                  /* +0x2ec */
    uint16_t    m_2fc, pad2fe;          /* +0x2fc */
    int         m_playerCount;          /* +0x300 */
    int         m_mapFileSize;          /* +0x304 */
    uint8_t     m_308, m_309, pad30a[2];/* +0x308 */
    int         m_30c;                  /* +0x30c */
    uint8_t     m_310, m_311, m_312, m_313, m_314, m_315, m_316, m_317, m_318, pad319[3]; /* +0x310 */
    int         m_setupCount;           /* +0x31c */
    MsvcString  m_briefingText;         /* +0x320 */
    MsvcString  m_tipsText;             /* +0x330 */
    MsvcString  m_title;                /* +0x340 */
    MsvcString  m_subtitle;             /* +0x350 */
    uint8_t     m_editorMap;            /* +0x360 */
    uint8_t     m_campaignMap;          /* +0x361 */
    uint8_t     m_362[9];               /* +0x362: a free slot of the map */
    uint8_t     m_36b[9];               /* +0x36b: random race */
    uint16_t   *m_preview;              /* +0x374: preview image (16 bit) */
    int         m_previewW, m_previewH; /* +0x378 */
    MsvcWString m_playerName[9];        /* +0x380 */
    MsvcWString m_playerName2[9];       /* +0x410 */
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
    bool        LoadMap(MsvcString name, int human, int arg2c, int preview, int checksums, int setup, int aiType,
                        int mode, int twoPlayers, int notTwo);
    bool        CheckMap(const MsvcString &name, int checksum);
    int         CountHumans() const;
    MsvcString *GetMapTitle(MsvcString *out) const;
    void        SetPlayerName2(int player, const MsvcWString &name);
};
}
static_assert(sizeof(CGameSettings) == 0x4C4, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_playerCount) == 0x300, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_briefingText) == 0x320, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_playerName) == 0x380, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_4a0) == 0x4A0, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_mapFile) == 0x10, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_arg2c) == 0x2C, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_058) == 0x58, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_playerType) == 0x5C, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_team) == 0x80, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_address) == 0xA4, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_0c8) == 0xC8, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_race) == 0x17C, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_1a0) == 0x1A0, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_1f4) == 0x1F4, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_218) == 0x218, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_gameMode) == 0x290, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_294) == 0x294, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_campaign) == 0x2B4, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_mission) == 0x2B8, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_tipsText) == 0x330, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_title) == 0x340, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_subtitle) == 0x350, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_4a5) == 0x4A5, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_4a6) == 0x4A6, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_editorMap) == 0x360, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_campaignMap) == 0x361, "CGameSettings");

/* hook targets */
extern "C" {
CGameSettings *CC_THISCALL S4R_CGameSettings_ctor(CGameSettings *self);
void        CC_THISCALL S4R_CGameSettings_dtor(CGameSettings *self);
void        CC_THISCALL S4R_CGameSettings_Reset(CGameSettings *self);
bool        CC_THISCALL S4R_CGameSettings_CheckMap(CGameSettings *self, const MsvcString *name, int checksum);
bool        CC_THISCALL S4R_CGameSettings_LoadMap(CGameSettings *self, MsvcString name, int human, int arg2c, int preview,
                                                  int checksums, int setup, int aiType, int mode, int twoPlayers, int notTwo);
int         CC_THISCALL S4R_CGameSettings_CountHumans(CGameSettings *self);
MsvcString *CC_THISCALL S4R_CGameSettings_GetMapTitle(CGameSettings *self, MsvcString *out);
void        CC_THISCALL S4R_CGameSettings_SetPlayerName2(CGameSettings *self, int player, const MsvcWString *name);
}

#endif
