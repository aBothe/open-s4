/* game/ai/CPlayerKindCursor.hpp - CPlayerKindCursor (the name is a guess, named after its job): a cursor over the objects of the kinds
   of one player. Five dwords: the kind being scanned at +0x00 (the counter), the object the cursor stands on at +0x04 (found, 0 when
   none), the player at +0x08, the first kind at +0x0C (set by the setup; the Next functions do not read it) and the last kind at
   +0x10 (limit). The objects of a kind form a chain by id: the next id is the word at +0x2A of the object, and an object counts when
   the dword at +0x14 has bit 24 or 25 (0x3000000) set. The three Next functions differ only in how the first object of a kind is
   found: CSettlers::Lookup (0x455720), the word table at 0x732058 (index kind + 6 * player) or CBuildingLists::FirstObject (0x426020).
   Namespace game::ai. */
#ifndef S4R_CPLAYERKINDCURSOR_HPP
#define S4R_CPLAYERKINDCURSOR_HPP

#include "msvc6.h"

namespace game::ai {

class CPlayerKindCursor {
public:
    uint32_t kind;       /* +0x00: the kind the cursor is on; Next counts it up */
    uint32_t found;      /* +0x04: the object the cursor stands on (0 when none) */
    uint32_t player;     /* +0x08: the player the objects belong to */
    uint32_t startKind;  /* +0x0C: the first kind (set by the setup; not read by the Next functions) */
    int32_t kindLimit;   /* +0x10: the last kind; Next gives up past it */

    /* 0x50BCD0 (thiscall; ret 0): NextSettler. The next object after found along its chain, or the first object of the next kind
       that has one (CSettlers::Lookup(player, kind)), whose dword at +0x14 has 0x3000000 set. Returns the object id (found), or 0
       when the cursor is done (found is then 0 too). */
    uint32_t NextSettler();

    /* 0x50BFA0 (thiscall; ret 0): NextWordHead. Same walk as NextSettler, but the first object of a kind is the word table at
       0x732058 at index kind + 6 * player. */
    uint32_t NextWordHead();

    /* 0x50C270 (thiscall; ret 0): NextBuilding. Same walk as NextSettler, but the first object of a kind is
       CBuildingLists::FirstObject(player, kind) (0x426020). */
    uint32_t NextBuilding();

    /* 0x50C1A0 (thiscall, no arguments; ret 0): SeekCounted (the name is a guess). From found itself, the cursor walks the chain
       (the next id is the word at +0x2A) until an object has the counting bits (0x3000000); found becomes that object, or 0 when the
       chain ends first. Returns the new found (the value the original leaves in eax). */
    uint32_t SeekCounted();

    /* 0x50BED0 (thiscall, no arguments; ret 0): SeekCountedAfterFound (the name is a guess). The walk starts at the object after
       found (its next id, the word at +0x2A) and tests the counting bits, but the step to the next object is missing: an object
       without the bits repeats the same test forever (bug of the original kept, BUGS.md row 242). Sets found and returns it. */
    uint32_t SeekCountedAfterFound();

    /* 0x50BC80 (thiscall; ret 0): BeginSettler. kind = startKind, found = CSettlers::Lookup(player, kind). Unless found counts, NextSettler runs.
       Returns found, or NextSettler's result (the value the original leaves in eax). */
    uint32_t BeginSettler();

    /* 0x50BF50 (thiscall; ret 0): BeginWordHead. The same start with the word table head (0x732058) and NextWordHead. */
    uint32_t BeginWordHead();

    /* 0x50C220 (thiscall; ret 0): BeginBuilding. The same start with CBuildingLists::FirstObject(player, kind) and NextBuilding. */
    uint32_t BeginBuilding();

    /* 0x50BEB0 (thiscall, no arguments; ret 0): SeekWordHead (the name is a guess). found = the word table head of (kind, player); when it
       is 0 or counts, that is the result, otherwise SeekCountedAfterFound runs (the original jumps to 0x50BED0). Returns found. */
    uint32_t SeekWordHead();

private:
    /* the shared walk; headOf(player, kind) gives the first object of a kind (0 when none). skipChainAtZero: when found is 0, the
       chain is not read (0x50C270 only; the other two read the table entry of id 0 as it is). */
    template <typename HeadOf>
    uint32_t NextWith(HeadOf headOf, bool skipChainAtZero);
};

}

static_assert(sizeof(game::ai::CPlayerKindCursor) == 0x14, "CPlayerKindCursor is five dwords");
static_assert(offsetof(game::ai::CPlayerKindCursor, kind) == 0x00, "CPlayerKindCursor layout");
static_assert(offsetof(game::ai::CPlayerKindCursor, found) == 0x04, "CPlayerKindCursor layout");
static_assert(offsetof(game::ai::CPlayerKindCursor, player) == 0x08, "CPlayerKindCursor layout");
static_assert(offsetof(game::ai::CPlayerKindCursor, startKind) == 0x0C, "CPlayerKindCursor layout");
static_assert(offsetof(game::ai::CPlayerKindCursor, kindLimit) == 0x10, "CPlayerKindCursor layout");

uint32_t CC_THISCALL S4R_CPlayerKindCursor_NextSettler(game::ai::CPlayerKindCursor *self); /* 0x50BCD0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CPlayerKindCursor_NextWordHead(game::ai::CPlayerKindCursor *self); /* 0x50BFA0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CPlayerKindCursor_NextBuilding(game::ai::CPlayerKindCursor *self); /* 0x50C270 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CPlayerKindCursor_SeekCounted(game::ai::CPlayerKindCursor *self); /* 0x50C1A0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CPlayerKindCursor_SeekFound(game::ai::CPlayerKindCursor *self); /* 0x50C1D0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CPlayerKindCursor_SeekCountedAfterFound(game::ai::CPlayerKindCursor *self); /* 0x50BED0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CPlayerKindCursor_BeginSettler(game::ai::CPlayerKindCursor *self); /* 0x50BC80 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CPlayerKindCursor_BeginWordHead(game::ai::CPlayerKindCursor *self); /* 0x50BF50 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CPlayerKindCursor_BeginBuilding(game::ai::CPlayerKindCursor *self); /* 0x50C220 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CPlayerKindCursor_SeekWordHead(game::ai::CPlayerKindCursor *self); /* 0x50BEB0 (thiscall, ret 0) */

#endif
