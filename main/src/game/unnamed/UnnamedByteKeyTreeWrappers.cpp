/* game/unnamed/UnnamedByteKeyTreeWrappers.cpp - 0x408610 and 0x40BF60 (see UnnamedByteKeyTreeWrappers.hpp).
 * Listing of 0x408610: push ecx; lea eax,[esp+2]; lea ecx,[esp+3]; push eax; push ecx; mov ecx,0x6829E0; call 0x408E60; pop ecx; ret.
 * The callee gets the tree as ecx, the address of byte 3 as its first stack argument and the address of byte 2 as its second.
 * The callee (0x408E60 and 0x40C560, the same code) is a std::map insert of two bytes: the node's key is the byte at its second
 * argument (byte 2 of the temporary) and its value the byte at its first (byte 3); a node whose key exists is freed again.
 * The temporary is the entry ecx itself (push ecx), so the key and value are bytes 2 and 3 of the ecx on entry. The entry ecx is
 * the thunk's only argument here (thiscall, no stack argument: the register is taken as `this` by the hook). */
#include "game/persistence/CLoadedObjectMap.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "msvc6.h"
#include "game/unnamed/UnnamedByteKeyTreeWrappers.hpp"

namespace {

using ByteKeyTreeInsertFn = void *(CC_THISCALL *)(void *tree, const uint8_t *firstByte, const uint8_t *secondByte);

const auto kInsertFunction408E60 = &S4R_PersistenceRegistry_Construct; /* 0x408E60 */
const auto kInsertFunction40C560 = &S4R_CLoadedObjectMap_ConstructTree; /* 0x40C560 */

/* the four bytes of the original's `push ecx` temporary, little-endian: byte 0 is the low byte of the entry ecx */
struct EntryEcxBytes {
    uint8_t bytes[4];
};

void *InsertEntryEcxBytes(uintptr_t insertFunction, uintptr_t tree, uintptr_t entryEcx)
{
    EntryEcxBytes temporary = {{0, 0, 0, 0}};
    for (uint32_t index = 0; index < 4; ++index) {
        temporary.bytes[index] = static_cast<uint8_t>(entryEcx >> (8 * index));
    }
    auto insert = reinterpret_cast<ByteKeyTreeInsertFn>(insertFunction);
    return insert(reinterpret_cast<void *>(tree), &temporary.bytes[3], &temporary.bytes[2]);
}

} /* namespace */

void *CC_THISCALL S4R_ByteKeyTreeInsert408610(uintptr_t entryEcx)
{
    void *const tree = InsertEntryEcxBytes(reinterpret_cast<uintptr_t>(kInsertFunction408E60), reinterpret_cast<uintptr_t>(&game::persistence::PersistenceRegistry()), entryEcx);
    S4R_NO_TAIL_JUMP();
    return tree;
}

void *CC_THISCALL S4R_ByteKeyTreeInsert40BF60(uintptr_t entryEcx)
{
    void *const tree = InsertEntryEcxBytes(reinterpret_cast<uintptr_t>(kInsertFunction40C560), reinterpret_cast<uintptr_t>(&game::persistence::CLoadedObjectMap::Tree()), entryEcx);
    S4R_NO_TAIL_JUMP();
    return tree;
}
