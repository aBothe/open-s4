/* game/ai/AIObjectTable_Sweep9.hpp - four lookups of the sweep K=9 in the object table at 0x738A4C (one pointer per id) and the sector
 * table at 0x7798A4 (one pointer per id). Namespace game::ai, next to AIObjectTable.hpp. The names describe what the code reads: the
 * owners of the fields are not known. */
#ifndef S4R_GAME_AI_AIOBJECTTABLE_SWEEP9_HPP
#define S4R_GAME_AI_AIOBJECTTABLE_SWEEP9_HPP

#include "msvc6.h"

namespace game::ai {

/* 0x508490 (cdecl, four stack arguments: the id and three out pointers; plain ret): the byte at +0x0A of the object goes to *byteField,
   the word at +0x0C to *wordField and the dword at +0x18 to *dwordField, each stored as a dword. No check of the object pointer. */
void ReadObjectFieldsAt0A0C18(uint32_t id, uint32_t *byteField, uint32_t *wordField, uint32_t *dwordField);

/* 0x508A80 (cdecl, one id; plain ret): -1 when the object is missing or its byte at +0x0A is not 8 (a building, as the callers read it);
   otherwise 1 when the byte at +0x1D of the object's list (the pointer at +0x58) is not 0, else 0. */
int32_t BuildingFlag1DOrMinusOne(uint32_t id);

/* 0x509760 (cdecl, one id; plain ret): 0 for an id of 0x4000 or more, else 1 when the sector table has an entry for the id (its
   pointer is not null), else 0. */
uint32_t SectorTableEntryPresent(uint32_t id);

/* 0x509A00 (thiscall, one stack argument: the pointer to the id; ret 4; returns al): when the id at *idPointer is positive, the object
   of the id is looked up. Its word at +0x2A replaces *idPointer, and 0x420290 (called by address, thiscall, ecx = the object) gives
   *result. A non-positive id gives false and writes nothing. A missing object, or one whose byte at +0x0A is not 8, reads the word at
   address 0x2A (the original faults there: bug of the original kept). */
bool ReplaceIdWithBuildingWord2A(int32_t *idPointer, uint32_t *result);

} /* namespace game::ai */

/* hook entries (the thunks name the original address) */
void CC_CDECL S4R_AIObjectTable_ReadFieldsAt0A0C18_508490(uint32_t id, uint32_t *byteField, uint32_t *wordField, uint32_t *dwordField); /* 0x508490 */
int32_t CC_CDECL S4R_AIObjectTable_BuildingFlag1DOrMinusOne_508A80(uint32_t id); /* 0x508A80 */
uint32_t CC_CDECL S4R_AIObjectTable_SectorTableEntryPresent_509760(uint32_t id); /* 0x509760 */
bool CC_THISCALL S4R_AIObjectTable_ReplaceIdWithBuildingWord2A_509A00(int32_t *idPointer, uint32_t *result); /* 0x509A00 (ret 4) */

#endif
