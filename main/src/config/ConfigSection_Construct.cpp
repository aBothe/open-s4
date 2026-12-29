/* config/ConfigSection_Construct.cpp - the constructor of ConfigSection, ConstructWithName (0x595370; thiscall, one stack argument:
 * the name, a const std::string * (the pointer itself); ret 4; returns this). FindSection (ConfigSectionLookup.cpp) calls it on a
 * new 0x20-byte block.
 *
 * The original, in order:
 *   1. the name is empty (allocator byte, no buffer, length 0, capacity 0); the key map's compare and allocator bytes and its
 *      multi flag are set (+0x10, +0x11, +0x18);
 *   2. the shared nil node of the section key maps is prepared: a 0x24-byte node with parent 0 and colour 1 (black). Under _Lockit
 *      the first section keeps it as the nil node (left and right 0); later sections free it. The nil's count (0xA32B74) is increased;
 *   3. the key map's head is a 0x24-byte node: parent the nil, colour 0 (red), left and right itself; the size is 0;
 *   4. the name is assigned from the argument: basic_string::assign(other, 0, npos), inlined by VC6 (a whole-buffer share with the
 *      buffer's count when the argument has one, else a grow and a copy).
 * The frame's unwind actions: a throw in state 0 releases the name; a throw in state 1 (step 4) erases the key map (0x595510),
 * then releases the name. */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_map.h"
#include "msvc6_string.h"
#include "util/GameHeap.hpp"
#include "UnwindGuard.hpp"
#include "config/ConfigSection.hpp"

using config::ConfigSection;
using msvc6::MsvcString;

namespace {

/* a node of a section key map (the element is 0x10 bytes; its colour is at +0x20) */
} /* namespace */

/* 0x595370 (thiscall, one stack argument: the name; ret 4; returns this) */
ConfigSection *ConfigSection::ConstructWithName(const MsvcString *sectionName)
{
    /* The original reads its stack argument as a byte here and stores it in the allocator byte of the name and in the compare
     * and allocator bytes of the key map. Those bytes are the empty allocator and comparator objects of VC6, and nothing reads
     * them: the byte is the low byte of the argument's pointer, as in the listing. */
    const uint8_t placeholderByte = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(sectionName));
    name.allocator = placeholderByte;
    name.ptr = nullptr;
    name.len = 0;
    name.res = 0;
    keys.compare = placeholderByte;
    keys.alloc = placeholderByte;
    keys.multi = 0;

    /* state 0 of the original's frame: a throw releases the name (it has no buffer yet) */
    msvc6::UnwindGuard releaseName([this] { msvcp_string_dtor(&name); });

    msvc6::SectionKeyMap::Init(keys);

    /* state 1 of the original's frame: a throw erases the key map, then releases the name (the guards run in reverse order) */
    msvc6::UnwindGuard eraseKeyMap([this] { msvc6::SectionKeyMap::Destroy(keys); });

    /* name.assign(*sectionName, 0, npos): the count is the argument's length, or npos when that is smaller */
    const unsigned npos = MSVCP60_npos;
    const unsigned sourceLength = sectionName->len;
    unsigned count = sourceLength;
    if (npos < sourceLength)
        count = npos;

    if (&name == sectionName) {
        /* assigning the string to itself: keep its first count characters */
        msvcp_string_erase(&name, count, npos);
        msvcp_string_erase(&name, 0, 0);
    } else {
        bool assigned = false;
        if (count != 0 && count == sourceLength) {
            /* the whole argument: share its buffer when its reference count (the byte before the buffer) is below 0xFE */
            uint8_t *sourceReferences = reinterpret_cast<uint8_t *>(const_cast<char *>(sectionName->CStr())) - 1;
            if (*sourceReferences < 0xFE) {
                msvcp_string_tidy(&name, true);
                name.ptr = const_cast<char *>(sectionName->CStr());
                name.len = sectionName->len;
                name.res = sectionName->res;
                ++*sourceReferences;
                assigned = true;
            }
        }
        if (!assigned && msvcp_string_grow(&name, count, true)) {
            __builtin_memcpy(name.ptr, sectionName->CStr(), count);
            name.len = count;
            name.ptr[count] = 0;
        }
    }

    eraseKeyMap.Dismiss();
    releaseName.Dismiss();
    return this;
}

/* hook thunk of config::ConfigSection::ConstructWithName (0x595370): thiscall, one stack argument (the name), ret 4; returns this */
config::ConfigSection *CC_THISCALL S4R_ConfigSection_ConstructWithName(ConfigSection *self, const MsvcString *sectionName)
{
    ConfigSection *constructed = self->ConstructWithName(sectionName);
    S4R_NO_TAIL_JUMP();
    return constructed;
}
