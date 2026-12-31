/* UserSettingsBlock.hpp - the block of 0x4C0 bytes that S4Editor.exe keeps at 0x46C880 and stores in "S4Editor.uif"
 * behind the dword 0x1DEC0027 (0x406DA0 reads it, 0x40D920 writes it). Fields are named where a ported function shows
 * their use; the others carry their offset. */
#ifndef S4E_MAINWINDOW_USERSETTINGSBLOCK_HPP
#define S4E_MAINWINDOW_USERSETTINGSBLOCK_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor::mainwindow {

#pragma pack(push, 1)

struct UserSettingsBlock {
    int32_t mainWindowLeft;       /* 0x000 */
    int32_t mainWindowTop;        /* 0x004 */
    int32_t mainWindowWidth;      /* 0x008 */
    int32_t mainWindowHeight;     /* 0x00C */
    int32_t mainWindowMaximized;  /* 0x010: 1 after a maximize, 0 after a restore (guess from WM_SIZE) */
    int32_t toolWindowLeft;       /* 0x014 */
    int32_t toolWindowTop;        /* 0x018 */
    int32_t toolWindowWidth;      /* 0x01C */
    int32_t toolWindowHeight;     /* 0x020 */
    int32_t value0x024;
    int32_t miniMapLeft;          /* 0x028 */
    int32_t miniMapTop;           /* 0x02C */
    int32_t value0x030;
    int32_t toolSizeIndex;        /* 0x034: index of the 8 sizes passed to 0x417BA0 (guess) */
    int32_t sprayActive;                  /* 0x038: check box 0x4D8 */
    int32_t value0x03C;
    int32_t value0x040;
    int32_t value0x044;
    int32_t toolSettingsLeft;             /* 0x048: screen position of the tool settings window */
    int32_t toolSettingsTop;              /* 0x04C */
    int32_t value0x050;
    int32_t activeParty;                  /* 0x054: the party that is placed for, 1-based */
    int32_t value0x058;           /* nonzero while the tool window shows the codes 300 to 309 (guess) */
    int32_t value0x05C;
    int32_t speckle;                      /* 0x060: check box 0x4EC */
    int32_t value0x064;
    int32_t value0x068;
    int32_t value0x06C;
    int32_t value0x070;
    int32_t value0x074;
    int32_t value0x078;
    int32_t value0x07C;
    int32_t value0x080;
    int32_t value0x084;
    int32_t value0x088;
    int32_t value0x08C;           /* the defaults leave it as it is */
    int32_t value0x090;
    int32_t value0x094;
    int32_t value0x098;
    int32_t value0x09C;
    int32_t value0x0A0;
    int32_t value0x0A4;
    int32_t brushes[8][16];       /* 0x0A8: the landscape object brushes (ConfirmedBrushes) */
    int32_t brushNumber;          /* 0x2A8 */
    uint16_t selectedTool;        /* 0x2AC: index into the table at 0x44F0C0 */
    uint8_t sprayDensity;                 /* 0x2AE: 1 to 25 */
    uint8_t toolWidth;                    /* 0x2AF: 1, 3, 6, 12 or typed */
    uint8_t value0x2B0;
    uint8_t miniMapBuildings;     /* 0x2B1: check box 0x533 */
    uint8_t miniMapSettlers;      /* 0x2B2: check box 0x534 */
    uint8_t miniMapObjects;       /* 0x2B3: check box 0x570 */
    uint8_t miniMapPiles;         /* 0x2B4: check box 0x571 */
    char mapFileName[0x3B9 - 0x2B5]; /* 0x2B5: "576_Demo.edm" at first (guess: the last map); length is a guess */
    char directory[0x104];        /* 0x3B9 */
    uint8_t unknown0x4BD[3];
};

#pragma pack(pop)

static_assert(offsetof(UserSettingsBlock, miniMapLeft) == 0x28, "UserSettingsBlock::miniMapLeft");
static_assert(offsetof(UserSettingsBlock, brushes) == 0xA8, "UserSettingsBlock::brushes");
static_assert(offsetof(UserSettingsBlock, miniMapBuildings) == 0x2B1, "UserSettingsBlock::miniMapBuildings");
static_assert(offsetof(UserSettingsBlock, mapFileName) == 0x2B5, "UserSettingsBlock::mapFileName");
static_assert(offsetof(UserSettingsBlock, directory) == 0x3B9, "UserSettingsBlock::directory");
static_assert(sizeof(UserSettingsBlock) == 0x4C0, "UserSettingsBlock size");

} // namespace editor::mainwindow

#endif
