/* game/MiniMapPalette.cpp - MiniMapPalette::Initialise (0x4F0A60; cdecl, no arguments; ret 0): the minimap palette tables.
   Called at 0x4C4AEC. The steps are those of the original, in its order:
     1. the 6 layer switches are cleared;
     2. 18 dwords from the own colour slot (0x7D1470) are set to -1;
     3. the 132 dwords of the kind table (0x7D1580) are cleared, and the 132 category dwords (0x7D1790) are set to 5;
     4. the single values of the kinds and the category table are set (listed below, the addresses in the comments);
     5. 12 dwords are copied into 0x7D1470..0x7D149F from three unnamed .data tables: for k = 0..3,
        dword 3k = A[k], 3k+1 = B[k], 3k+2 = C[k] (A at 0x7D14F8, B at 0x7D14E0, C at 0x7D14C8, 4 bytes each). The first
        nine dwords are the own, allied and enemy colours (CPlayerViewColors) and the last three the other objects' colour;
     6. S4R_UpdatePlayerColors (0x4F0BC0, hooked) runs;
     7. for each player p = 1..NumPlayers: the graphics engine's GetPlayerColor (the colour of the player's record,
        CPlayerInfo +0x14) writes the ground colour of slot p (0x7D152C + 12 (p - 1)).
   Only the values at the listed addresses are taken from the listing; the meaning of the kind table at 0x7D1580 is not known. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/MiniMapPalette.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CPlayerViewColors.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "engine/IGfxEngine.hpp"

namespace game {
namespace {

/* the unnamed .data tables the copy reads (4 dwords each, see the file comment) */
const uint32_t kCopySourceA = EXE_ADDRESS(0x007D14F8u);
const uint32_t kCopySourceB = EXE_ADDRESS(0x007D14E0u);
const uint32_t kCopySourceC = EXE_ADDRESS(0x007D14C8u);

constexpr int      kCopyBlocks       = 4;   /* three dwords each: 12 dwords */
constexpr int      kMinusOneDwords   = 18;  /* 0x48 bytes from 0x7D1470 are set to -1; the copy overwrites the first 12 */
constexpr int      kLayerSwitchCount = 6;
constexpr unsigned kKindCount        = 0x84; /* 132 kinds are cleared and set */
constexpr int      kDefaultCategory  = 5;

/* the dword before the category table (0x7D177C, the kind -5): not known, set to 8 */
const uint32_t kBeforeCategoryTable = EXE_ADDRESS(0x007D177Cu);

} /* namespace */

void MiniMapPalette::Initialise()
{
    /* 1. the layer switches */
    for (unsigned c = 0; c < kLayerSwitchCount; c++)
        LayerSwitchRef(c) = 0;

    /* 2. the own colour slot and the slots after it (CPlayerViewColors::Own is 0x7D1470) */
    int *colours = CPlayerViewColors::Own();
    for (int d = 0; d < kMinusOneDwords; d++)
        colours[d] = -1;

    /* 3. the kind table is cleared, the category table is set to the default category */
    for (unsigned k = 0; k < kKindCount; k++) {
        KindRef(k)     = 0;
        CategoryRef(k) = kDefaultCategory;
    }

    /* 4. the single values, by kind (the kind table and the category table) */
    KindRef(1) = 4;                     /* 0x7D1584 */
    KindRef(2) = 2;                     /* 0x7D1588 */
    KindRef(4) = 2;                     /* 0x7D1590 */
    KindRef(8) = 1;                     /* 0x7D15A0 */
    KindRef(10) = 1;                    /* 0x7D15A8 */
    KindRef(22) = 2;                    /* 0x7D15D8 */
    CategoryRef(1) = 2;                 /* 0x7D1794 */
    CategoryRef(2) = 1;                 /* 0x7D1798 */
    CategoryRef(4) = 1;                 /* 0x7D17A0 */
    CategoryRef(8) = 0;                 /* 0x7D17B0 */
    CategoryRef(10) = 0;                /* 0x7D17B8 */
    CategoryRef(22) = 1;                /* 0x7D17E8: the settler with a role (the key kSettlerWithRoleKey) */
    CategoryRef(127) = 3;               /* 0x7D198C */
    *reinterpret_cast<int *>(kBeforeCategoryTable) = 8;

    /* 5. the copy: the three unnamed tables into the colour slots */
    const int *a = reinterpret_cast<const int *>(kCopySourceA);
    const int *b = reinterpret_cast<const int *>(kCopySourceB);
    const int *c = reinterpret_cast<const int *>(kCopySourceC);
    for (int k = 0; k < kCopyBlocks; k++) {
        colours[3 * k]     = a[k];
        colours[3 * k + 1] = b[k];
        colours[3 * k + 2] = c[k];
    }

    /* 6. the colours of the players as seen by the local player (hooked at 0x4F0BC0) */
    S4R_UpdatePlayerColors();

    /* 7. the ground colour of each player's slot from the graphics engine; the count is read at each step, as in the original */
    for (int p = 1; p <= CPlayerManager::NumPlayers(); p++) {
        int player = static_cast<int>(CPlayerManager::Info(p).colour);
        engine::IGfxEngine::Current()->GetPlayerColor(player, GroundColourRef(static_cast<unsigned>(p)).c);
    }
}

} /* namespace game */

/* hook entry point: 0x4F0A60 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_MiniMapPalette_Initialise()
{
    game::MiniMapPalette::Initialise();
}
