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
using KeyNode = msvc6::TreeNode<msvc6::Opaque<0x10>>;

/* the shared nil node of the section key maps (0xA32B78) and its reference count (0xA32B74), both under _Lockit; the same pair is
 * released by ConfigSection::DestructBody (ConfigSection_Destruct.cpp) */
KeyNode *&SharedNilNode()
{
    return GAME_VAR(KeyNode *, EXE_ADDRESS(0x00A32B78));
}

int &SharedNilRefs()
{
    return GAME_VAR(int, EXE_ADDRESS(0x00A32B74));
}

/* 0x595510 (thiscall: ecx = the key map, the section's +0x10; plain ret): erases the key map, frees its head and releases the shared
 * nil node. Called by address: it is the unwind action of state 1 and is not rebuilt yet. */
void EraseKeyMapOriginal(msvc6::Tree<KeyNode> *keys)
{
    ((void (CC_THISCALL *)(void *))EXE_ADDRESS(0x00595510))(keys);
}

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

    /* the shared nil node: allocated first, kept by the first section, otherwise freed after the lock is released */
    KeyNode *candidateNil = util::NewBytes<KeyNode>(0x24);
    candidateNil->parent = nullptr;
    msvc6::TreeColor(candidateNil) = 1;

    char lock[4];
    MSVCP60_Lockit_ctor(lock);
    KeyNode *unusedNil = nullptr;
    if (SharedNilNode() == nullptr) {
        SharedNilNode() = candidateNil;
        candidateNil->left = nullptr;
        candidateNil->right = nullptr;
    } else {
        unusedNil = candidateNil;
    }
    ++SharedNilRefs();
    MSVCP60_Lockit_dtor(lock);
    if (unusedNil != nullptr)
        msvc6::OperatorDelete(unusedNil);

    /* the key map's head: parent the shared nil, red, linked to itself on both sides; the size is 0 */
    KeyNode *const nil = SharedNilNode();
    KeyNode *const head = util::NewBytes<KeyNode>(0x24);
    head->parent = nil;
    msvc6::TreeColor(head) = 0;
    keys.head = head;
    keys.size = 0;
    head->left = head;
    head->right = head;

    /* state 1 of the original's frame: a throw erases the key map, then releases the name (the guards run in reverse order) */
    msvc6::UnwindGuard eraseKeyMap([this] { EraseKeyMapOriginal(&keys); });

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
