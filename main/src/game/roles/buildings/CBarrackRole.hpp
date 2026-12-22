/* game/roles/buildings/CBarrackRole.hpp - the barrack's building role (RTTI CBarrackRole, vtable 0x5C439C), derived from
   IBuildingRole (game/roles/IBuildingRole.hpp). The object is built by the original code (the constructor and the stream
   loader 0x41D740 are not rebuilt); its size is not confirmed (the fields below reach +0x190).
   Rebuilt here: the scalar deleting destructor (slot 2, 0x41D6E0) and its body (0x41D700), slot 0 (type id), slot 7 (the
   footprint lookup), the dump (slot 1), the constant slots 10, 11, 17, 19, 20, 23 and 28. Still original: the step (slot 3),
   the shared slots of the interface. Also rebuilt: slot 5 (0x41E030, the building image and the pile records), slot 6 (0x41D960,
   the start: the piles of the footprint records) and slot 22 (0x41E220, the event to the event engine with the id list's states).

   Fields after the interface's 0x178 bytes (the destructor 0x41D700, the footprint lookup 0x41D920, the loader 0x41D740):
     +0x178 footprint: the record of the footprint table (0x68CFB0, 0x350-byte records) chosen by slot 7
     +0x17C mode: 2 after the constructor; the loader reads it from the stream
     +0x180 flag180: the byte argument of the stream constructor 0x41D740 (the name is a guess)
     +0x184 ids / +0x188 idsEnd / +0x18C idsCap: a vector of 16-bit object ids (the destructor frees it) */
#ifndef S4R_CBARRACKROLE_HPP
#define S4R_CBARRACKROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CBarrackRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CBarrackRole : public IBuildingRole {
public:
    /* 0x41D6E0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2, the scalar deleting
       destructor. Runs DestructorBody, then frees the block when bit 0 of the flags is set. */
    game::roles::IBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x41D700 (thiscall, no arguments; ret 0): the destructor body. Frees the id vector (+0x184), clears its three pointers
       and sets the vptr back to IBuildingRole (0x5C4244). */
    void DestructorBody();

    /* 0x41D6A0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628138) */
    int TypeId();

    /* 0x41D6B0 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrueSlot10();

    /* 0x41D6C0 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
    bool ReturnTrueSlot11();

    /* 0x41D680 (thiscall, one argument; ret 4): virtual slot 17, empty */
    void NoOpSlot17(int unused);

    /* 0x41DAF0 (thiscall, two arguments; ret 8): virtual slot 19, returns true */
    bool ReturnTrueSlot19(int a, int b);

    /* 0x41E3B0 (thiscall, one argument; ret 4): virtual slot 20, empty (the barrack's own override of the init slot) */
    void NoOpSlot20(int unused);

    /* 0x41D6D0 (thiscall, two arguments; ret 8): virtual slot 23, empty */
    void NoOpSlot23(int a, int b);

    /* 0x41D690 (thiscall, no arguments; ret 0): virtual slot 28, returns 11 */
    int ReturnConstSlot28();

    /* 0x41D850 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (IBuildingRole::Dump), then
       " 3 ", " mode " (the byte at +0x17C as an int), " count " (the number of ids, the byte of the vector length in 16-bit
       entries), then " id " for each id (16-bit values). */
    void Dump(msvc6::OStream &stream);

    /* 0x41D920 (thiscall, one argument: the object; ret 4): virtual slot 7, the footprint record of the object: the record
       of the table at 0x68CFB0 at index 83 * (byte +0x20 & 0xF) + word +0xC (the record is 0x350 bytes), stored at +0x178 */
    void SelectFootprint(game::simulation::ObjectBase *obj);

    /* 0x41E030 (thiscall, two arguments: the object, the out block; ret 8): virtual slot 5. RunBaseStep on the object, then
       StoreBuildingImage with the object's type as the job, then for each id of the vector (+0x184 to +0x188) whose object has
       byte +0x49 equal to 1 (no kind test, no null test), CPile::WriteImageRecord writes a 16-byte record at out + 0x218,
       the next one 16 bytes further. */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record);

    /* 0x41D960 (thiscall, one argument: the object; ret 4): virtual slot 6, the start of the role. RoleBaseInit (0x42A160), mode = 2,
       then for each record of the footprint (the count is the signed byte at +0x39; the records are 16 bytes from +0x3C): a pile is
       created by CPileManager::Create at the object's cell plus the record's offsets (kind byte +0x3E, role byte +0x3F), the pile
       gets the object's id (0x41A400), the cell word of the pile's cell goes to 0x402DB0 when nonzero, and the pile's id is appended
       to the id vector. Then slot 22 with (object, 0) when the object has flag 0x200, a local object (vptr 0x5C2524) that holds the
       owner id goes to the object's slot 31 when flag 0x1000 is set, and the object's task is 0x1F. The EH frame of the original
       (0x5B2158) guards only the local object; it has no catch block and is not reproduced. */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x41E220 (thiscall, two arguments: the object and the flag; ret 8): virtual slot 22. Stores the object's kind, type and owner
       data and the building counts (CBuildingLists::CountOf, modes 0 and 1) in the globals at 0x794230 to 0x794245, then for each
       id of the vector: slot 10 and slot 15 of the id's object go to the bytes at 0x794245 and 0x794244 (two bytes apart). Last, an
       event (type 0x25C when the flag is set, else 0x25A; lParam 0x794230) goes to the event engine. Returns the event engine's
       answer (bool, in al; the upper bytes of eax are not kept). The EH frame (0x5B21B9, no catch block) is not reproduced. */
    uint8_t Slot22(game::simulation::ObjectBase *obj, int flag);

    /* 0x41DB00 (thiscall, one argument: the key; ret 4): virtual slot 13. Walks the id vector (+0x184) and returns the first
       id whose object's slot 15 equals the key; 0 when there is no vector or no match. */
    uint32_t FindIdWhereValue(int key);

    /* the fields after the interface's 0x178 bytes */
    uint8_t   *footprint;    /* +0x178: the footprint record of the object (slot 7) */
    uint8_t    mode;         /* +0x17C: the state byte, 2 after the constructor (the name is a guess) */
    char       pad17D[3];
    uint8_t    flag180;      /* +0x180: the byte argument of the stream constructor 0x41D740 (the name is a guess) */
    char       pad181[3];
    uint16_t  *ids;          /* +0x184: the vector of 16-bit object ids (begin) */
    uint16_t  *idsEnd;       /* +0x188: the vector's end */
    uint16_t  *idsCap;       /* +0x18C: the vector's capacity end */
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CBarrackRole, footprint) == 0x178, "footprint");
static_assert(offsetof(CBarrackRole, mode) == 0x17C, "mode");
static_assert(offsetof(CBarrackRole, flag180) == 0x180, "flag180");
static_assert(offsetof(CBarrackRole, ids) == 0x184, "ids");
static_assert(offsetof(CBarrackRole, idsEnd) == 0x188, "idsEnd");
static_assert(offsetof(CBarrackRole, idsCap) == 0x18C, "idsCap");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall) */
game::roles::IBuildingRole *CC_THISCALL S4R_CBarrackRole_ScalarDeleting(game::roles::buildings::CBarrackRole *self, unsigned flags);
void CC_THISCALL S4R_CBarrackRole_DestructorBody(game::roles::buildings::CBarrackRole *self);
int CC_THISCALL S4R_CBarrackRole_TypeId(game::roles::buildings::CBarrackRole *self);
uint8_t CC_THISCALL S4R_CBarrackRole_ReturnTrueSlot10(game::roles::buildings::CBarrackRole *self);
uint8_t CC_THISCALL S4R_CBarrackRole_ReturnTrueSlot11(game::roles::buildings::CBarrackRole *self);
void CC_THISCALL S4R_CBarrackRole_NoOpSlot17(game::roles::buildings::CBarrackRole *self, int unused);
uint8_t CC_THISCALL S4R_CBarrackRole_ReturnTrueSlot19(game::roles::buildings::CBarrackRole *self, int a, int b);
void CC_THISCALL S4R_CBarrackRole_NoOpSlot20(game::roles::buildings::CBarrackRole *self, int unused);
uint32_t CC_THISCALL S4R_CBarrackRole_FindIdWhereValue(game::roles::buildings::CBarrackRole *self, int key); /* 0x41DB00 */
void CC_THISCALL S4R_CBarrackRole_NoOpSlot23(game::roles::buildings::CBarrackRole *self, int a, int b);
int CC_THISCALL S4R_CBarrackRole_ReturnConstSlot28(game::roles::buildings::CBarrackRole *self);
void CC_THISCALL S4R_CBarrackRole_Dump(game::roles::buildings::CBarrackRole *self, void *stream);
void CC_THISCALL S4R_CBarrackRole_SelectFootprint(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CBarrackRole_StepAndDraw(game::roles::buildings::CBarrackRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x41E030 */
void CC_THISCALL S4R_CBarrackRole_Slot6(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj); /* 0x41D960 */
uint8_t CC_THISCALL S4R_CBarrackRole_Slot22(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj, int flag); /* 0x41E220 */

#endif
