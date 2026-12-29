/* game/ecosector/CEcoPlayerTables.hpp - CEcoPlayerTables: a view of CEcoManager's per-player tables (0x53 players). No class of
   the original: CEcoManager's slots take the object as a plain pointer. The names are those of the offset constants. */
#ifndef S4R_CECOPLAYERTABLES_HPP
#define S4R_CECOPLAYERTABLES_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/ecosector/CEcoBlockQueue.hpp"
#include "game/ecosector/CEcoListItemList.hpp"
#include "game/ecosector/CEcoSiteCandidateList.hpp"

namespace game::ecosector {

struct CEcoPlayerTables {
    static constexpr uint32_t kPlayers = 0x53;

    void    *vtable;
    uint32_t owner;                        /* +0x04: the sector id (CEcoManager::kIndexField) */
    uint8_t  pad008[0x10 - 0x008];
    uint32_t playerDword[kPlayers];        /* +0x10: written by 0x4FAEF0 (slot 3), read by 0x4FE450 and slot 5 */
    uint8_t  active[kPlayers];             /* +0x15C: the player's state is set up */
    uint8_t  cleared1AF[kPlayers];         /* +0x1AF */
    uint8_t  cleared202[kPlayers];         /* +0x202 */
    uint8_t  cleared255[kPlayers];         /* +0x255 */
    uint8_t  cleared2A8[kPlayers];         /* +0x2A8 */
    uint8_t  pad2FB;
    uint8_t  elements2FC[kPlayers][0xA10]; /* +0x2FC: destroyed by 0x4F6BF0 */
    uint8_t  entryVector[kPlayers][0x10];  /* +0x3462C: vector header per player (begin +4, end +8) */
    uint8_t  pairLists[kPlayers][0x10];    /* +0x34B5C */
    uint8_t  sectorBits[kPlayers][0x200];  /* +0x3508C: a bit per sector */
    uint32_t cleared3F68C[kPlayers];       /* +0x3F68C */
    uint32_t cleared3F7D8[kPlayers];       /* +0x3F7D8 */
    uint32_t cleared3F924[kPlayers];       /* +0x3F924 */
    uint32_t cleared3FA70[kPlayers];       /* +0x3FA70 */
    uint32_t cleared3FBBC[kPlayers];       /* +0x3FBBC */
    uint32_t cleared3FD08[kPlayers];       /* +0x3FD08 */

    CEcoBlockQueue &Queue(uint32_t kind) { return *reinterpret_cast<CEcoBlockQueue *>(elements2FC[kind]); }
    CEcoListItemList &Entries(uint32_t kind) { return *reinterpret_cast<CEcoListItemList *>(entryVector[kind]); }
    CEcoSiteCandidateList &Sites(uint32_t kind) { return *reinterpret_cast<CEcoSiteCandidateList *>(pairLists[kind]); }
};
static_assert(offsetof(CEcoPlayerTables, playerDword) == 0x10, "playerDword");
static_assert(offsetof(CEcoPlayerTables, active) == 0x15C, "active");
static_assert(offsetof(CEcoPlayerTables, elements2FC) == 0x2FC, "elements2FC");
static_assert(offsetof(CEcoPlayerTables, entryVector) == 0x3462C, "entryVector");
static_assert(offsetof(CEcoPlayerTables, pairLists) == 0x34B5C, "pairLists");
static_assert(offsetof(CEcoPlayerTables, sectorBits) == 0x3508C, "sectorBits");
static_assert(offsetof(CEcoPlayerTables, cleared3F68C) == 0x3F68C, "cleared3F68C");
static_assert(offsetof(CEcoPlayerTables, cleared3FD08) == 0x3FD08, "cleared3FD08");

} /* namespace game::ecosector */

#endif
