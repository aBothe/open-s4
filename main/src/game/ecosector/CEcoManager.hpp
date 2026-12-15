/* game/ecosector/CEcoManager.hpp - CEcoManager (vtable 0x5F5264; RTTI ".?AVCEcoManager@@"; the interface IAIEcoManager has the
   vtable 0x5F53BC). Nine vtable slots are rebuilt so far (0, 31, 32, 33, 34, 35, 73, 74, 75), and none of them uses the object: they are static
   members, and the thiscall hook thunks call them. Slot 0 returns 2; slot 34 is a virtual call on its argument and a table lookup (the callee is not decoded); slots 32 and 33 read a field of their argument, a CEcoEntry (CEcoEntry.hpp: field8 at +0x08 and field4 at +0x04; the type's name and the rest of its layout are provisional). Slot 73 (0x4FAE40) returns a dword at +0x20 of the object that the global pointer 0xA32A04
   holds. Slot 74 (0x4FAE50) returns the word at 0x66E5C0 + index * 4, minus one. Slot 75 (0x4FAE70) stores two signed bytes of
   the table at 0x66E6EC + index * 4 (the first at +0, the second at +1) through two out pointers. The tables are constant data
   of the exe; their names are not known.
   Namespace game::ecosector. */
#ifndef S4R_CECOMANAGER_HPP
#define S4R_CECOMANAGER_HPP

#include "msvc6.h"
#include "game/ecosector/CEcoEntry.hpp"

namespace game::ecosector {
class CEcoManager {
public:
    static int32_t Constant2();                                                   /* 0x4F7790 (slot 0, ret 4) */
    static int32_t Lookup48(const void *object);                                  /* 0x4F9140 (slot 34, ret 4) */
    static int32_t Lookup83(const void *object, uint32_t offset, uint32_t table); /* 0x4F9100 (slot 31), 0x4F9160 (slot 35), ret 8 */
    static int32_t Field4Of(const CEcoEntry *entry);                                /* 0x4F77A0 (slot 33, ret 4) */
    static int32_t Field8Of(const CEcoEntry *entry);                                /* 0x4FBB60 (slot 32, ret 4) */
    static int32_t Field20OfGlobalObject();                                       /* 0x4FAE40 (slot 73, ret 4) */
    static int32_t WordTableMinusOne(uint32_t index);                             /* 0x4FAE50 (slot 74, ret 4) */
    static void    ByteTablePair(uint32_t index, int32_t *first, int32_t *second); /* 0x4FAE70 (slot 75, ret 0xC) */
};
}

/* hook entry points (thiscall, with the stack arguments of each slot) */
int32_t CC_THISCALL S4R_CEcoManager_Slot0(game::ecosector::CEcoManager *self, uint32_t unused);
int32_t CC_THISCALL S4R_CEcoManager_Slot34(game::ecosector::CEcoManager *self, const void *object);
int32_t CC_THISCALL S4R_CEcoManager_Slot31(game::ecosector::CEcoManager *self, const void *object, uint32_t offset);
int32_t CC_THISCALL S4R_CEcoManager_Slot35(game::ecosector::CEcoManager *self, const void *object, uint32_t offset);
int32_t CC_THISCALL S4R_CEcoManager_Slot32(game::ecosector::CEcoManager *self, const game::ecosector::CEcoEntry *entry);
int32_t CC_THISCALL S4R_CEcoManager_Slot33(game::ecosector::CEcoManager *self, const game::ecosector::CEcoEntry *entry);
int32_t CC_THISCALL S4R_CEcoManager_Slot73(game::ecosector::CEcoManager *self, uint32_t unused);
int32_t CC_THISCALL S4R_CEcoManager_Slot74(game::ecosector::CEcoManager *self, uint32_t index);
void CC_THISCALL S4R_CEcoManager_Slot75(game::ecosector::CEcoManager *self, uint32_t index, int32_t *first, int32_t *second);

#endif
