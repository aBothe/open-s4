/**
 * @file COwnedObjectList_Lifetime.cpp
 * @brief COwnedObjectList: the base constructor (0x58F6E0) and the destructor body (0x58F740) (see COwnedObjectList.hpp)
 */

#include "engine/ExeImage.hpp"
#include "game/COwnedObjectList.hpp"
#include "msvc6_string.h"

namespace {

/* the name part of the base constructor 0x58EF50 (XmlNode::Construct; thiscall, owner and source; ret 8): it builds the name
 * at +0x04, stores the owner at +0x14 and writes the vtable 0x604CE8 last. This class uses the same layout for its name. */
const uintptr_t kNameConstructorAddr = EXE_ADDRESS(0x0058EF50u);
/* the name part of the destructor 0x58F0B0 (XmlNode::DestroyBase; thiscall, no arguments; ret 0): vtable 0x604CE8, name released */
const uintptr_t kNameDestructorAddr = EXE_ADDRESS(0x0058F0B0u);
/* the vtable this base writes (the derived classes overwrite it after their constructor) */
const uintptr_t kListVtable = EXE_ADDRESS(0x00604D18u);
/* the element protocol (see the header): slot 0 is the deleting destructor, called with flag 1 */
constexpr unsigned kElementSlotDelete = 0;
constexpr uint32_t kDeleteFlag = 1u;

typedef void(CC_THISCALL *NameConstructFn)(void *, game::COwnedObjectList *, const msvc6::MsvcString *);
typedef void(CC_THISCALL *NameDestructFn)(void *);

} /* namespace */

namespace game {

/* 0x58F6E0 (thiscall, two stack arguments: the owner, the source; ret 8; returns this): the name part (0x58EF50) runs first,
 * then the flag (the low byte of the source argument, stored at +0x18), the vector slots are zeroed and the vtable 0x604D18 is
 * written last. */
COwnedObjectList *COwnedObjectList::Construct(COwnedObjectList *owner, const msvc6::MsvcString *source)
{
    reinterpret_cast<NameConstructFn>(kNameConstructorAddr)(this, owner, source);
    flag = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(source) & 0xFFu);
    begin = nullptr;
    end = nullptr;
    capacityEnd = nullptr;
    reserved28 = 0;
    vtable = reinterpret_cast<void *>(kListVtable);
    return this;
}

/* 0x58F740 (thiscall, no arguments; ret 0): the vtable is written first. Every element is deleted through its slot 0 with flag 1
 * (the end is read again on every step, as the original does), the slot buffer is released (operator delete 0x5AFEF6), the
 * three pointers are cleared, and the name part 0x58F0B0 runs last. */
void COwnedObjectList::DestroyBody()
{
    vtable = reinterpret_cast<void *>(kListVtable);
    for (void **slot = begin; slot < end; ++slot) {
        void *const element = *slot;
        if (element != nullptr) {
            reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t)>(VFUNC(element, kElementSlotDelete))(element, kDeleteFlag);
        }
    }
    msvc6::OperatorDelete(begin);
    begin = nullptr;
    end = nullptr;
    capacityEnd = nullptr;
    reinterpret_cast<NameDestructFn>(kNameDestructorAddr)(this);
}

} /* namespace game */

/* hook thunk of 0x58F6E0: thiscall, owner and source as stack arguments (ret 8); returns this in eax */
game::COwnedObjectList *CC_THISCALL S4R_COwnedObjectList_Construct(game::COwnedObjectList *self, game::COwnedObjectList *owner,
                                                                   const msvc6::MsvcString *source)
{
    game::COwnedObjectList *const result = self->Construct(owner, source);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook thunk of 0x58F740: thiscall, no arguments (ret 0) */
void CC_THISCALL S4R_COwnedObjectList_DestroyBody(game::COwnedObjectList *self)
{
    self->DestroyBody();
    S4R_NO_TAIL_JUMP();
}
