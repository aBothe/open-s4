/* game/objects/ObjectFlags.hpp - ObjectFlags: the bits of ObjectBase::flags (+0x14). The exe has no names for them; each name is
   taken from the code that sets or tests the bit. BitN = meaning not known (N is the bit number). */
#ifndef S4R_GAME_OBJECTS_OBJECTFLAGS_HPP
#define S4R_GAME_OBJECTS_OBJECTFLAGS_HPP

#include <stdint.h>
#include "game/objects/ObjectClass.hpp"

namespace game::simulation {

enum class ObjectFlags : uint32_t {
    ClassMask    = 0x0000000F,   /* settlers: ORed in from the per-type byte table at 0x72E0B4; switched on by ObjectValue (0x4A9710) */
    Marked       = 0x00000010,   /* temple/work role slot 18 sets and clears it on listed objects (guess) */
    Bit5         = 0x00000020,   /* piles: set while linkedObjectId > 0; settlers: carrier and thief test it */
    InCellList   = 0x00000040,   /* CellObjectList and CEcoSector link and unlink */
    RoleFirst    = 0x00000080,   /* settler: the role's slot 15 runs first, once */
    Visible      = 0x00000100,   /* drawn when (flags & 0x80100) == 0x100 (guess) */
    Selected     = 0x00000200,   /* CInputProcessor selection */
    SelectedAux  = 0x00000400,   /* second selection flag; carts and transports also use it as state */
    Bit11        = 0x00000800,   /* settlers */
    Working      = 0x00001000,   /* buildings: the owner's working switch; BaseSlot8 toggles it (events 7 and 8) and the stop-all input (CStateGame_Input) acts only on buildings with it; tested before economy, temple and input actions. Settlers and piles also set it at creation */
    Selectable   = 0x00002000,   /* box select marks only objects with it */
    SettlerGoal  = 0x00002000,   /* settlers: set by the goal events and the logic step */
    SelectableAux= 0x00004000,   /* selects with SelectedAux instead of Selected (guess) */
    Held         = 0x00008000,   /* inside a building or on a flyer; UnregisterUnlessHeld skips it */
    Bit16        = 0x00010000,   /* a new owned building; cargo slots of carts and ships */
    Bit17        = 0x00020000,   /* cargo slots of carts and ships */
    Bit18        = 0x00040000,   /* one vehicle state test */
    Hidden       = 0x00080000,   /* only tested, to suppress drawing (guess) */
    SettlerTask  = 0x00100000,   /* set for a goal of an object (cleared by the logic step) */
    Bit21        = 0x00200000,
    Bit22        = 0x00400000,
    Stunned      = 0x00800000,   /* settlers: set on a victim of the dark temple's strike (CDarkTempleRole) and of the soldiers' hit (CSoldierRole); RoleStep stands still while it is set and the attack skips it */
    UnderConstruction = 0x01000000, /* a building site: CBuildingSiteRole sets it at the start and clears it when the building is finished */
    Bit25        = 0x02000000,   /* not renamed. Candidate "Finished": CBuildingSiteRole clears UnderConstruction and sets this at the end, and settlers, carts and vehicles set it at creation. Guess; the rename touches 57 files */
    OutOfAction  = 0x04000000,   /* settler logic skipped; excluded from building searches and boarding (guess) */
    Bit27        = 0x08000000,
    AreaWatchOff = 0x10000000,   /* settlers: set by ClearAreaWatchFlags (no enemy near), cleared by SetAreaWatchFlags (0x30000 on); WatchAreaInterval waits 15 or 45 by it. The name is inferred from that code */
    OnUpdateList = 0x20000000,   /* LOGIC_UPDATE_FLAG */
    EventHandled = 0x20000000,   /* settlers: the event was converted into a goal */
    Bit30        = 0x40000000,   /* set in CSettlers_Place only */
    EventPending = 0x80000000,   /* ObjectBase::ConvertEventIntoGoal */
};

/* the bits as an integer, for save, load, printing and calls into the original */
constexpr uint32_t Bits(ObjectFlags f) { return static_cast<uint32_t>(f); }

constexpr ObjectFlags operator|(ObjectFlags a, ObjectFlags b) { return static_cast<ObjectFlags>(Bits(a) | Bits(b)); }
constexpr ObjectFlags operator&(ObjectFlags a, ObjectFlags b) { return static_cast<ObjectFlags>(Bits(a) & Bits(b)); }
constexpr ObjectFlags operator~(ObjectFlags a) { return static_cast<ObjectFlags>(~Bits(a)); }
inline ObjectFlags &operator|=(ObjectFlags &a, ObjectFlags b) { return a = a | b; }
inline ObjectFlags &operator&=(ObjectFlags &a, ObjectFlags b) { return a = a & b; }

/* the class nibble, one definition for both directions: ClassValue(v) is the flag bits of class v (for AddFlag, RemoveFlag),
   ClassOf(f) reads it back (ObjectBase::FlagClass is ClassOf(flags)); a table index or a bit of a class mask casts it to a number */
constexpr ObjectFlags ClassValue(ObjectClass c) { return static_cast<ObjectFlags>(c) & ObjectFlags::ClassMask; }
constexpr ObjectClass ClassOf(ObjectFlags f) { return static_cast<ObjectClass>(Bits(f & ObjectFlags::ClassMask)); }

}

#endif
