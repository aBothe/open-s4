/* game/states/SGameOptions.hpp - SGameOptions */
#ifndef S4R_GAME_STATES_SGAMEOPTIONS_HPP
#define S4R_GAME_STATES_SGAMEOPTIONS_HPP

#include "msvc6.h"
#include "game/states/SPlayerOption.hpp"

namespace game::states::game {

/* The in-game options as the options panels show them (CStateGame + 0xE4): FillOptions copies the settings
   (GAMESETTINGS.cfg, the globals at 0x7B8xxx) in, ApplyOptions writes the panel's values back. */
struct SGameOptions {
    int     f00;              /* +0xE4: 0 */
    int     screenMode;       /* +0xE8: Screenmode */
    int     f08;              /* +0xEC: the value of 0x7B8E74 */
    int     textureQuality;   /* +0xF0 */
    uint8_t c0f4, c0f5;       /* +0xF4: control enable flags */
    uint8_t padF6[2];
    int     landscapeHardware; /* +0xF8 */
    uint8_t c0fc, c0fd;       /* +0xFC */
    uint8_t padFE[2];
    int     objectHardware;   /* +0x100 */
    uint8_t c104, c105;       /* +0x104 */
    uint8_t pad106[2];
    int     filtering;        /* +0x108 */
    uint8_t objectHardwareOn; /* +0x10C */
    uint8_t c10d;             /* +0x10D */
    uint8_t pad10E[2];
    int     f110;             /* +0x110: 1 */
    int     soundFXVolume;    /* +0x114 */
    int     musicVolume;      /* +0x118 */
    int     voiceChatVolume;  /* +0x11C */
    int     voiceChatMicro;   /* +0x120 */
    uint8_t musicEnabled;     /* +0x124 */
    uint8_t soundFXEnabled;   /* +0x125 */
    uint8_t voiceChatEnabled; /* +0x126 */
    uint8_t mp3UserFolder;    /* +0x127 */
    int     f128;             /* +0x128: 2 */
    int     extendedTooltip;  /* +0x12C */
    uint8_t borderScroll;     /* +0x130 */
    uint8_t pad131[3];
    int     scrollStep;       /* +0x134 */
    uint8_t popupAllMsgs;     /* +0x138 */
    uint8_t pad139[3];
    int     f13c;             /* +0x13C: 3 */
    int     msgLevelMask;     /* +0x140 */
    int     msgHistory;       /* +0x144 */
    int     f148;             /* +0x148: 4 */
    int     pad14C;
    int     f150;             /* +0x150: the game settings' +0x58 (the number of players) */
    int     localPlayer0;     /* +0x154: the local player, 0-based */
    SPlayerOption players[8]; /* +0x158: index = player number - 1 */
};

} /* namespace game::states::game */

#endif
