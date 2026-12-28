/**
 * @file CLibraryArchive_AddRoot_Sweep7.cpp
 * @brief io::archive::CLibraryArchive::AddRoot (0x59BE30): appends a root to the list of the library builder (see CLibraryArchive.hpp)
 * @details
 *   AddRoot (thiscall, four stack arguments: rootPath, flags, fileMask, prefix; ret 0x10) allocates a ThreeStringNode (0x14 bytes,
 *   all fields zeroed first), copies the root path (a trailing backslash is removed: the copy is one byte shorter), copies the
 *   file mask (a null mask becomes "*", the two bytes of the original's data at 0x6526D0), copies the prefix when it is not null,
 *   stores the flags and appends the node at the tail of the list at +0 (the head is the object's first dword).
 *   An empty root path returns before the append; the node stays allocated and unlinked (the original does the same).
 *
 *   Not called by S4_Main.exe: no call or absolute reference to 0x59BE30 is in the image (scanned for E8 and the 32-bit value).
 *   The port is checked by reading the listing only; no game route runs it.
 *
 *   An allocation failure is followed by the original's null access (no check), as in the original.
 */
#include "s4.h"
#include "io/archive/CLibraryArchive.hpp"
#include "util/GameHeap.hpp"
#include "msvc6_crt.h"

using io::archive::CLibraryArchive;

static_assert(sizeof(CLibraryArchive::ThreeStringNode) == 0x14, "CLibraryArchive::ThreeStringNode size");
static_assert(offsetof(CLibraryArchive::ThreeStringNode, flags) == 0x0C, "ThreeStringNode::flags");
static_assert(offsetof(CLibraryArchive::ThreeStringNode, next) == 0x10, "ThreeStringNode::next");

namespace io {
namespace archive {

namespace {

/* the copy of a text with its terminating NUL on the game's heap (the original's new of strlen + 1, then the copy) */
char *CopyWithTerminator(const char *text, size_t length)
{
    char *copy = util::NewBytes<char>(length + 1);
    memcpy(copy, text, length + 1);
    return copy;
}

} /* namespace */

/* 0x59BE30 (thiscall, four stack arguments: rootPath, flags, fileMask, prefix; ret 0x10). Original listing, to its last ret:
 *   0059be30 push ecx
 *   0059be31 push ebx
 *   0059be32 push ebp
 *   0059be33 push esi
 *   0059be34 push edi
 *   0059be35 mov dword ptr [esp + 0x10], ecx
 *   0059be39 push 0x14
 *   0059be3b call 0x5b0242
 *   0059be40 xor ebp, ebp
 *   0059be42 add esp, 4
 *   0059be45 cmp eax, ebp
 *   0059be47 je 0x59be59
 *   0059be49 mov dword ptr [eax], ebp
 *   0059be4b mov dword ptr [eax + 0x10], ebp
 *   0059be4e mov dword ptr [eax + 4], ebp
 *   0059be51 mov dword ptr [eax + 8], ebp
 *   0059be54 mov dword ptr [eax + 0xc], ebp
 *   0059be57 mov ebp, eax
 *   0059be59 mov ebx, dword ptr [esp + 0x18]
 *   0059be5d or ecx, 0xffffffff
 *   0059be60 mov edi, ebx
 *   0059be62 xor eax, eax
 *   0059be64 repne scasb al, byte ptr es:[edi]
 *   0059be66 not ecx
 *   0059be68 dec ecx
 *   0059be69 mov esi, ecx
 *   0059be6b je 0x59bf89
 *   0059be71 cmp byte ptr [esi + ebx - 1], 0x5c
 *   0059be76 jne 0x59be97
 *   0059be78 push esi
 *   0059be79 call 0x5b0242
 *   0059be7e push esi
 *   0059be7f push ebx
 *   0059be80 push eax
 *   0059be81 mov dword ptr [ebp], eax
 *   0059be84 call dword ptr [0x5c1744]   ; MSVCRT.dll!strncpy
 *   0059be8a mov eax, dword ptr [ebp]
 *   0059be8d add esp, 0x10
 *   0059be90 mov byte ptr [eax + esi - 1], 0
 *   0059be95 jmp 0x59bec5
 *   0059be97 inc esi
 *   0059be98 push esi
 *   0059be99 call 0x5b0242
 *   0059be9e mov edx, eax
 *   0059bea0 mov edi, ebx
 *   0059bea2 or ecx, 0xffffffff
 *   0059bea5 xor eax, eax
 *   0059bea7 add esp, 4
 *   0059beaa mov dword ptr [ebp], edx
 *   0059bead repne scasb al, byte ptr es:[edi]
 *   0059beaf not ecx
 *   0059beb1 sub edi, ecx
 *   0059beb3 mov eax, ecx
 *   0059beb5 mov esi, edi
 *   0059beb7 mov edi, edx
 *   0059beb9 shr ecx, 2
 *   0059bebc rep movsd dword ptr es:[edi], dword ptr [esi]
 *   0059bebe mov ecx, eax
 *   0059bec0 and ecx, 3
 *   0059bec3 rep movsb byte ptr es:[edi], byte ptr [esi]
 *   0059bec5 mov esi, dword ptr [esp + 0x20]
 *   0059bec9 test esi, esi
 *   0059becb je 0x59beea
 *   0059becd mov edi, esi
 *   0059becf or ecx, 0xffffffff
 *   0059bed2 xor eax, eax
 *   0059bed4 repne scasb al, byte ptr es:[edi]
 *   0059bed6 not ecx
 *   0059bed8 push ecx
 *   0059bed9 call 0x5b0242
 *   0059bede mov edx, eax
 *   0059bee0 add esp, 4
 *   0059bee3 mov dword ptr [ebp + 4], edx
 *   0059bee6 mov edi, esi
 *   0059bee8 jmp 0x59befe
 *   0059beea push 2
 *   0059beec call 0x5b0242
 *   0059bef1 mov edx, eax
 *   0059bef3 add esp, 4
 *   0059bef6 mov dword ptr [ebp + 4], edx
 *   0059bef9 mov edi, 0x6526d0
 *   0059befe or ecx, 0xffffffff
 *   0059bf01 xor eax, eax
 *   0059bf03 repne scasb al, byte ptr es:[edi]
 *   0059bf05 not ecx
 *   0059bf07 sub edi, ecx
 *   0059bf09 mov eax, ecx
 *   0059bf0b mov esi, edi
 *   0059bf0d mov edi, edx
 *   0059bf0f shr ecx, 2
 *   0059bf12 rep movsd dword ptr es:[edi], dword ptr [esi]
 *   0059bf14 mov ecx, eax
 *   0059bf16 and ecx, 3
 *   0059bf19 rep movsb byte ptr es:[edi], byte ptr [esi]
 *   0059bf1b mov esi, dword ptr [esp + 0x24]
 *   0059bf1f mov ecx, dword ptr [esp + 0x1c]
 *   0059bf23 test esi, esi
 *   0059bf25 mov dword ptr [ebp + 0xc], ecx
 *   0059bf28 je 0x59bf62
 *   0059bf2a mov edi, esi
 *   0059bf2c or ecx, 0xffffffff
 *   0059bf2f xor eax, eax
 *   0059bf31 repne scasb al, byte ptr es:[edi]
 *   0059bf33 not ecx
 *   0059bf35 push ecx
 *   0059bf36 call 0x5b0242
 *   0059bf3b mov edx, eax
 *   0059bf3d mov edi, esi
 *   0059bf3f or ecx, 0xffffffff
 *   0059bf42 xor eax, eax
 *   0059bf44 add esp, 4
 *   0059bf47 mov dword ptr [ebp + 8], edx
 *   0059bf4a repne scasb al, byte ptr es:[edi]
 *   0059bf4c not ecx
 *   0059bf4e sub edi, ecx
 *   0059bf50 mov eax, ecx
 *   0059bf52 mov esi, edi
 *   0059bf54 mov edi, edx
 *   0059bf56 shr ecx, 2
 *   0059bf59 rep movsd dword ptr es:[edi], dword ptr [esi]
 *   0059bf5b mov ecx, eax
 *   0059bf5d and ecx, 3
 *   0059bf60 rep movsb byte ptr es:[edi], byte ptr [esi]
 *   0059bf62 mov eax, dword ptr [esp + 0x10]
 *   0059bf66 mov ecx, dword ptr [eax]
 *   0059bf68 test ecx, ecx
 *   0059bf6a je 0x59bf87
 *   0059bf6c mov eax, dword ptr [ecx + 0x10]
 *   0059bf6f test eax, eax
 *   0059bf71 je 0x59bf7c
 *   0059bf73 mov ecx, eax
 *   0059bf75 mov eax, dword ptr [ecx + 0x10]
 *   0059bf78 test eax, eax
 *   0059bf7a jne 0x59bf73
 *   0059bf7c pop edi
 *   0059bf7d mov dword ptr [ecx + 0x10], ebp
 *   0059bf80 pop esi
 *   0059bf81 pop ebp
 *   0059bf82 pop ebx
 *   0059bf83 pop ecx
 *   0059bf84 ret 0x10
 *   0059bf87 mov dword ptr [eax], ebp
 *   0059bf89 pop edi
 *   0059bf8a pop esi
 *   0059bf8b pop ebp
 *   0059bf8c pop ebx
 *   0059bf8d pop ecx
 *   0059bf8e ret 0x10
 */
void CLibraryArchive::AddRoot(const char *rootPath, uint32_t flags, const char *fileMask, const char *prefix)
{
    ThreeStringNode *const node = util::NewBytes<ThreeStringNode>(sizeof(ThreeStringNode));
    node->strings[0] = nullptr;
    node->strings[1] = nullptr;
    node->strings[2] = nullptr;
    node->flags = 0;
    node->next = nullptr;

    /* an empty root path ends here: the node is not linked (the original returns from this point) */
    const size_t pathLength = strlen(rootPath);
    if (pathLength == 0) {
        return;
    }
    if (rootPath[pathLength - 1] == '\\') {
        /* a trailing backslash is dropped: the copy is pathLength bytes, its last byte is the terminator */
        char *const copy = util::NewBytes<char>(pathLength);
        node->strings[0] = copy;
        memcpy(copy, rootPath, pathLength);
        copy[pathLength - 1] = '\0';
    } else {
        node->strings[0] = CopyWithTerminator(rootPath, pathLength);
    }

    /* the file mask: a null mask gives "*" (the two bytes at 0x6526D0 of the original) */
    if (fileMask != nullptr) {
        node->strings[1] = CopyWithTerminator(fileMask, strlen(fileMask));
    } else {
        node->strings[1] = CopyWithTerminator("*", 1);
    }

    node->flags = flags;

    /* the prefix inside the library: a null prefix stays null */
    if (prefix != nullptr) {
        node->strings[2] = CopyWithTerminator(prefix, strlen(prefix));
    }

    /* appended at the tail of the list at +0 (the head is stored in the object itself) */
    if (threeStringNodes == nullptr) {
        threeStringNodes = node;
    } else {
        ThreeStringNode *tail = threeStringNodes;
        while (tail->next != nullptr) {
            tail = tail->next;
        }
        tail->next = node;
    }
}

} /* namespace archive */
} /* namespace io */

/* hook entry point (thiscall, four stack arguments, ret 0x10) */

void CC_THISCALL S4R_CLibraryArchive_AddRoot(io::archive::CLibraryArchive *self, const char *rootPath, uint32_t flags, const char *fileMask, const char *prefix)
{
    self->AddRoot(rootPath, flags, fileMask, prefix);
    S4R_NO_TAIL_JUMP();
}
