/* game/ai/AIObjectTable.hpp - the AI's lookups in CObjectList (a pointer per id; id 0 is none). The position
   of an object (MapPosition) is the dword at its +0x18 (x in the low word, y in the high word, whole cells). Original: 0x5082E0 (cdecl, one id).
   Namespace game::ai. */
#ifndef S4R_AIOBJECTTABLE_HPP
#define S4R_AIOBJECTTABLE_HPP

#include "game/objects/ObjectFlags.hpp"
#include "msvc6.h"
#include "game/map/MapPosition.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"

namespace game::ai {
/* 0x5082C0: the word at +0xC of the object with the given id (its kind, as the callers read it) */
uint32_t ObjectWordC(uint32_t id);
/* 0x508940: 1 when the object's list (the pointer at +0x5C) has the byte 0x11 at +0xC, else 0 */
uint32_t ObjectListKindIs11(uint32_t id);
/* 0x5082E0: the position (+0x18) of the object with the given id; no check of the id or the pointer */
game::map::MapPosition ObjectPackedPosition(uint32_t id);
/* 0x508250 (cdecl, one id; plain ret): 0 when the object is missing, else MapCellRecordLow of the object's cell (the low word of the
   tile record of its cell in table A). The id is not checked, as the original. */
uint32_t ObjectCellRecordLow(uint32_t id);
/* 0x508230: 0 when the id is not positive or the object is missing, else the dword at +4 of the object */
uint32_t ObjectDword4(int32_t id);
/* 0x5084C0 (cdecl, one id): the kind nibble of the object, the low 4 bits of its field14 (+0x14); no check of the id */
uint32_t ObjectKindNibble(uint32_t id);
/* 0x5084E0 (cdecl, four arguments: the id, type, x, y; plain ret): the kind nibble of the object to *type, the low word of
   its dword at +0x18 to *x and the high word (signed) to *y; no check of the object (as the original) */
void ObjectTypePosition(uint32_t id, uint32_t *type, int32_t *x, int32_t *y);
/* 0x5089A0 (cdecl, one id): the word at +0x2A of the object when it is a building (kind 0x08), else 0 */
uint32_t BuildingWord2AOrZero(uint32_t id);
/* 0x508360 (cdecl, two arguments (the id, the kind), plain ret): false for no object; else true when the kind nibble of
   field14 (+0x14) is the kind and field14 has bit 0x3000000 (bit 24 or 25) set */
bool ObjectKindNibbleFlagged(uint32_t id, uint32_t kind);
/* 0x508390 (cdecl, one id, plain ret): field14 (+0x14) of the object; no check of the object pointer (see BUGS.md) */
game::simulation::ObjectFlags ObjectField14(uint32_t id);
/* 0x5082F0 (cdecl, one id, plain ret): true when the object exists and field14 (+0x14) has bit 24 or 25 set (the id is an entry) */
bool ObjectFlag24Or25(uint32_t id);
/* 0x508310 (cdecl, one id, plain ret): bit 25 of field14 (+0x14) of the object; false for no object */
bool ObjectFlag25(uint32_t id);
/* 0x5089C0 (cdecl, two arguments: the id and the sector, plain ret): true when the object is a building (kind 8), its bit 25 of
   field14 is set, and the low word of the tile record of its cell (CBuilding::point4C, table A) equals the sector argument. The
   Recruitment tick (CAIAgentRecruitment) calls it through the original address. */
bool BuildingCellSectorIs(uint32_t id, uint32_t sector);
/* 0x5083A0 (cdecl, one id, plain ret): the high nibble of the byte at +0x20 of the object (its kind as the callers read it);
   no check of the object pointer, as the original */
uint32_t ObjectByte20HighNibble(uint32_t id);
/* 0x5083C0 (cdecl, two arguments: the id, the bits, plain ret): sets the bits in field14 (+0x14) of the object */
void ObjectSetField14Bits(uint32_t id, uint32_t bits);
/* 0x5083E0 (cdecl, two arguments: the id, the bits, plain ret): clears the bits in field14 (+0x14) of the object */
void ObjectClearField14Bits(uint32_t id, uint32_t bits);
/* 0x508330 (cdecl, two arguments: the id, the serial, plain ret): true when the object exists, field14 has bit 24 or 25,
   and its serial (+0x04) equals the argument; false for no object */
bool ObjectFlag24Or25AndSerial(uint32_t id, uint32_t serial);
/* 0x5085F0 (cdecl, four arguments: the id, x, y, flag): the object of the id, cast to IMovingEntity (nothing when the cast
   fails), gets a CEntityEvent {vtable 0x5C2524, event 0x11, type 0xD, data0 4 when the flag's low byte is 0 else 0, data1
   (y << 16) + x, data2 0} through its vtable slot 20. The meaning of the event (placing a unit) is a guess from the callers. */
void PostPlaceEvent(uint32_t id, uint32_t x, uint32_t y, uint32_t flag);
/* 0x5088A0 (cdecl, one id argument; ret 0): the step run for a flagged member after its place event (the Dark Tribe's
   CNotifyCellItems loop). A vehicle (kind 0x02 or 0x04) of the id gets a CEntityEvent {vtable 0x5C2524, event 0x11, type 0xD,
   data0 0x12, data1 0, data2 0} through its slot 20. No class owns it: it reads the object table only. */
void FlaggedObjectStep(uint32_t id);
/* 0x508400 (cdecl, the id and the flag, ret 0): with flag bit 0 and no aiMember yet, and field14 bit 24 or 25, a new 0x18-byte
   record (the word id at +0) becomes aiMember and is returned; otherwise aiMember is returned (null for no object) */
taskforce::CAITaskForceMember *AttachRecord(uint32_t id, uint32_t flag);
}

/* hook entry point (cdecl; the rebuilt code of AIObjectTable.cpp) */
uint32_t CC_CDECL S4R_AIObjectTable_WordC(uint32_t id);            /* 0x5082C0 */
uint32_t CC_CDECL S4R_AIObjectTable_ListKindIs11(uint32_t id);     /* 0x508940 */
uint32_t CC_CDECL S4R_AIObjectTable_PackedPosition(uint32_t id);   /* 0x5082E0 */
uint32_t CC_CDECL S4R_AIObjectTable_Dword4(int32_t id);            /* 0x508230 */
uint32_t CC_CDECL S4R_AIObjectTable_CellRecordLow_508250(uint32_t id); /* 0x508250 */
uint32_t CC_CDECL S4R_AIObjectTable_KindNibble(uint32_t id);      /* 0x5084C0 */
void CC_CDECL S4R_AIObjectTable_TypePosition(uint32_t id, uint32_t *type, int32_t *x, int32_t *y); /* 0x5084E0 */
uint32_t CC_CDECL S4R_AIObjectTable_BuildingWord2A(uint32_t id);  /* 0x5089A0 */
bool CC_CDECL S4R_AIObjectTable_KindNibbleFlagged(uint32_t id, uint32_t kind); /* 0x508360 */
uint32_t CC_CDECL S4R_AIObjectTable_Field14(uint32_t id);         /* 0x508390 */
bool CC_CDECL S4R_AIObjectTable_Flag24Or25(uint32_t id);          /* 0x5082F0 */
bool CC_CDECL S4R_AIObjectTable_Flag25(uint32_t id);              /* 0x508310 */
uint32_t CC_CDECL S4R_AIObjectTable_ByteNibble20(uint32_t id);   /* 0x5083A0 */
void CC_CDECL S4R_AIObjectTable_SetField14Bits(uint32_t id, uint32_t bits);   /* 0x5083C0 */
void CC_CDECL S4R_AIObjectTable_ClearField14Bits(uint32_t id, uint32_t bits); /* 0x5083E0 */
bool CC_CDECL S4R_AIObjectTable_Flag24Or25AndSerial(uint32_t id, uint32_t serial); /* 0x508330 */
void CC_CDECL S4R_AIObjectTable_PostPlaceEvent(uint32_t id, uint32_t x, uint32_t y, uint32_t flag); /* 0x5085F0 */
void CC_CDECL S4R_AIObjectTable_FlaggedObjectStep(uint32_t id); /* 0x5088A0 */
game::ai::taskforce::CAITaskForceMember *CC_CDECL S4R_AIObjectTable_AttachRecord(uint32_t id, uint32_t flag); /* 0x508400 */

uint32_t CC_CDECL S4R_AIObjectTable_Dword4C_508AB0(uint32_t id);  /* 0x508AB0 */
bool CC_CDECL S4R_AIObjectTable_BuildingCellSectorIs(uint32_t id, uint32_t sector); /* 0x5089C0 */
#endif
