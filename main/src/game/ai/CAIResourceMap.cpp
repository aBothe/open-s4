/**
 * @file CAIResourceMap.cpp
 * @brief game::ai::CAIResourceMap: the AI's resource map (Init 0x50E280, Stop 0x50E880, SetupConstants 0x50DFD0)
 * @details
 *   Init (0x50E280, cdecl, static; the class game::ai::CAIResourceMap in CAIResourceMap.hpp): clears the tables, sets
 *   the block count n = width >> 4 and 0x805E28 = (n*n+0x2F)/48, then two passes over the blocks through 0x50E390,
 *   0x50E530, 0x50E6A0 and 0x50E430. The width check reports through BB_Support. CAIMain::Start calls it.
 *   Stop (0x50E880, cdecl, static): clears the ready flag at 0x805EC0; called from CAIMain::Stop.
 *   SetupConstants (0x50DFD0, cdecl, static): sets the 16 dwords at 0x805E74 to 7 and four constants; called from Init.
 *   The callees stay original, behind the macros above.
 *   Verification: checkrets 0 mismatches; romans1 and dark-test A/B identical for all three (the original run with the
 *   hook skipped). Stop's runtime path is not reached by the seed traces. The random map gives 27 CRASH lines
 *   (0xE06D7363) with Init.
 */
#include "msvc6.h"
#include "game/ai/CAIResourceMap.hpp"
#include "game/map/Landscape.hpp"

namespace {

#define FUN_0050E390_Block       ((void (CC_CDECL *)(int, int))0x0050E390)            /* ret 0: (x, y) of the block */
#define FUN_0050E530_Test        ((uint8_t (CC_CDECL *)(int, int))0x0050E530)         /* ret 0: (x, y); the result is in al */
#define FUN_0050E6A0_Block       ((void (CC_CDECL *)(int, int))0x0050E6A0)            /* ret 0: (x, y), run when the test is set */
#define FUN_0050E430_Block       ((void (CC_CDECL *)(int, int))0x0050E430)            /* ret 0: (x, y) of the block (second pass) */

/* BBSupportDbgReport (stdcall, the import at 0x5C1054): (int, const char *, unsigned, const char *); it answers an int */
#define BBSupportDbgReport_Import ((int (CC_STDCALL *)(int, const char *, unsigned, const char *))IAT_PTR(0x005C1054))

} /* namespace */

namespace game::ai {

/* 0x50E880 (cdecl, no arguments, ret 0): the ready flag is cleared (mov [0x805EC0], 0). Called by CAIMain::Stop.
 * Static: it does not use this. */
void CAIResourceMap::Stop()
{
    GAME_VAR(uint32_t, 0x00805EC0) = 0;
}

/* 0x50DFD0 (cdecl, no arguments, ret 0): the 16 dwords from 0x805E74 are set to 7 (rep stosd, so 0x805E74 .. 0x805EB0); then
 * 1 to 0x805E78, 2 to 0x805E84, 3 to 0x805E98 and 4 to 0x805E7C, in that order. Static: it does not use this. */
void CAIResourceMap::SetupConstants()
{
    for (int i = 0; i < 16; ++i)
        GAME_VAR(uint32_t, 0x00805E74 + 4 * i) = 7;
    GAME_VAR(uint32_t, 0x00805E78) = 1;
    GAME_VAR(uint32_t, 0x00805E84) = 2;
    GAME_VAR(uint32_t, 0x00805E98) = 3;
    GAME_VAR(uint32_t, 0x00805E7C) = 4;
}

/* 0x50E280 (cdecl, ret 0). The stores in the original's order: the 16 dwords and the word at 0x7DA8D8 .. 0x7DA918 are cleared;
 * -1 to 0x805E2C; 0 to 0x805EB4; then Stop (0x50E880) and SetupConstants (0x50DFD0). The width is read from 0x6829A8: the copy at 0x7DA91C, the block count
 * n = width >> 4 at 0x805E3C, and 0x805E28 = (n * n + 0x2F) / 48 (the original's multiply by 0xAAAAAAAB and shift right 5, which is
 * exactly this quotient for an unsigned value). 0x805E2C is not reset again here; 0x805EB8 and 0x805EBC are 0; then the table at
 * 0x7DA928 (0xAD40 dwords) is cleared. A width above 0x400, or not a multiple of 16, reports and stops (no 0x805EC0 = 1).
 * Otherwise the first pass runs 0x50E390 on each block (x inner, y outer) and, when 0x50E530 says so, 0x50E6A0; the second
 * pass runs 0x50E430 on each block. Then 0x805EC0 = 1. */
void CAIResourceMap::Init()
{
    uint32_t *head = reinterpret_cast<uint32_t *>(0x007DA8D8);
    for (int i = 0; i < 16; ++i)
        head[i] = 0;
    GAME_VAR(uint16_t, 0x007DA918) = 0;
    GAME_VAR(int32_t, 0x00805E2C) = -1;
    GAME_VAR(uint32_t, 0x00805EB4) = 0;
    Stop();
    SetupConstants();

    const int32_t width = game::map::Landscape::Get().Size();
    GAME_VAR(int32_t, 0x007DA91C) = width;
    const int32_t blocks = width >> 4;
    GAME_VAR(int32_t, 0x00805E3C) = blocks;
    const uint32_t count = static_cast<uint32_t>(blocks) * static_cast<uint32_t>(blocks) + 0x2F;
    GAME_VAR(uint32_t, 0x00805E28) = count / 48;
    GAME_VAR(uint32_t, 0x00805EBC) = 0;
    GAME_VAR(uint32_t, 0x00805EB8) = 0;

    uint32_t *table = reinterpret_cast<uint32_t *>(0x007DA928);
    for (int i = 0; i < 0xAD40; ++i)
        table[i] = 0;

    if (width > 0x400 || (width & 0xF) != 0) {
        /* the report of the original: the message, the line 0x308 and the file of AI_ResourceMap.cpp; a breakpoint when it answers 1 */
        const int answer = BBSupportDbgReport_Import(1, reinterpret_cast<const char *>(0x0065F300), 0x308,
                                                     reinterpret_cast<const char *>(0x0065F344));
        if (answer == 1)
            __asm__ volatile("int3");
        return;
    }

    if (blocks > 0) {
        for (int y = 0; y < blocks; ++y) {
            for (int x = 0; x < blocks; ++x) {
                FUN_0050E390_Block(x, y);
                if (FUN_0050E530_Test(x, y))
                    FUN_0050E6A0_Block(x, y);
            }
        }
        for (int y = 0; y < blocks; ++y) {
            for (int x = 0; x < blocks; ++x)
                FUN_0050E430_Block(x, y);
        }
    }
    GAME_VAR(uint32_t, 0x00805EC0) = 1;
}

} /* namespace game::ai */

void CC_CDECL S4R_CAIResourceMap_Init()
{
    game::ai::CAIResourceMap::Init();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
}

void CC_CDECL S4R_CAIResourceMap_Stop()
{
    game::ai::CAIResourceMap::Stop();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIResourceMap_SetupConstants()
{
    game::ai::CAIResourceMap::SetupConstants();
    S4R_NO_TAIL_JUMP();
}
