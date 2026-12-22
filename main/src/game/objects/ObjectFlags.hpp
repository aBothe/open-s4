/* game/objects/ObjectFlags.hpp - ObjectFlags: the bits of ObjectBase::flags (+0x14). The exe has no names for them; each name is
   taken from the code that sets or tests the bit. BitN = meaning not known (N is the bit number). */
#ifndef S4R_GAME_OBJECTS_OBJECTFLAGS_HPP
#define S4R_GAME_OBJECTS_OBJECTFLAGS_HPP

#include "msvc6.h"

namespace game::simulation {

enum class ObjectFlags : uint32_t {
    ClassMask    = 0x0000000F,   /* settlers: ORed in from the per-type byte table at 0x72E0B4; switched on by ObjectValue (0x4A9710) */
    Marked       = 0x00000010,   /* temple/work role slot 18 sets and clears it on listed objects (guess) */
    Bit5         = 0x00000020,   /* piles: set while word52 > 0; settlers: carrier and thief test it */
    InCellList   = 0x00000040,   /* CellObjectList and CEcoSector link and unlink */
    RoleFirst    = 0x00000080,   /* settler: the role's slot 15 runs first, once */
    Visible      = 0x00000100,   /* drawn when (flags & 0x80100) == 0x100 (guess) */
    Selected     = 0x00000200,   /* CInputProcessor selection */
    SelectedAux  = 0x00000400,   /* second selection flag; carts and transports also use it as state */
    Bit11        = 0x00000800,   /* settlers */
    Bit12        = 0x00001000,   /* buildings: tested before economy, temple and input actions */
    Selectable   = 0x00002000,   /* box select marks only objects with it */
    SettlerGoal  = 0x00002000,   /* settlers: set by the goal events and the logic step */
    SelectableAux= 0x00004000,   /* selects with SelectedAux instead of Selected (guess) */
    Held         = 0x00008000,   /* inside a building or on a flyer; UnregisterUnlessHeld skips it */
    Bit16        = 0x00010000,   /* a new owned building; cargo slots of carts and ships */
    Bit17        = 0x00020000,   /* cargo slots of carts and ships */
    Bit18        = 0x00040000,   /* one vehicle state test */
    Hidden       = 0x00080000,   /* only tested, to suppress drawing (guess) */
    Bit20        = 0x00100000,   /* settlers: SettlerTask */
    SettlerTask  = 0x00100000,   /* set for a goal of an object (cleared by the logic step) */
    Bit21        = 0x00200000,
    Bit22        = 0x00400000,
    Bit23        = 0x00800000,
    Bit24        = 0x01000000,   /* with Bit25: a valid target for the AI */
    Bit25        = 0x02000000,   /* military buildings read the garrison only when set */
    OutOfAction  = 0x04000000,   /* settler logic skipped; excluded from building searches and boarding (guess) */
    Bit27        = 0x08000000,
    Bit28        = 0x10000000,
    OnUpdateList = 0x20000000,   /* LOGIC_UPDATE_FLAG */
    EventHandled = 0x20000000,   /* settlers: the event was converted into a goal */
    Bit30        = 0x40000000,   /* set in CSettlers_Place only */
    EventPending = 0x80000000,   /* ObjectBase::ConvertEventIntoGoal */
};

/* a value for the class nibble (ClassMask) */
constexpr ObjectFlags ClassValue(unsigned v) { return static_cast<ObjectFlags>(v & 0xFu); }

/* the bits as an integer, for save, load, printing and calls into the original */
constexpr uint32_t Bits(ObjectFlags f) { return static_cast<uint32_t>(f); }
constexpr bool Any(ObjectFlags f) { return Bits(f) != 0; }

constexpr ObjectFlags operator|(ObjectFlags a, ObjectFlags b) { return static_cast<ObjectFlags>(Bits(a) | Bits(b)); }
constexpr ObjectFlags operator&(ObjectFlags a, ObjectFlags b) { return static_cast<ObjectFlags>(Bits(a) & Bits(b)); }
constexpr ObjectFlags operator~(ObjectFlags a) { return static_cast<ObjectFlags>(~Bits(a)); }
inline ObjectFlags &operator|=(ObjectFlags &a, ObjectFlags b) { return a = a | b; }
inline ObjectFlags &operator&=(ObjectFlags &a, ObjectFlags b) { return a = a & b; }

}

#endif
