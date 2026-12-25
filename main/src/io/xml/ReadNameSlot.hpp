/*
 * ReadNameSlot: the out-object of the name readers 0x58AE20 (ReadName) and 0x58AEE0 (ReadNmtoken), and the local slot of the
 * declaration readers that call them (the owner class is not known; a guess).
 *
 *   +0x00: flag, a byte. The declaration readers take the low byte of their reader argument into it (the original's stack
 *          argument is read as a byte as well as a dword). No cleanup reads it back.
 *   +0x04: data, a block with a reference count byte in front of it (data[-1]). Release: 0 or 0xFF frees the block
 *          (operator delete at 0x5AFEF6 on data - 1), any other value is decremented.
 *   +0x08: size, +0x0C: capacity (written by ReadName through 0x58DFF0; the readers do not read them).
 *
 * The destructor is the cleanup of the original's normal path and of its unwind path (the EH frame).
 */
#ifndef S4R_IO_XML_READNAMESLOT_HPP
#define S4R_IO_XML_READNAMESLOT_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

struct ReadNameSlot {
    uint8_t flag;       /* +0x00 */
    uint8_t *data;      /* +0x04 */
    uint32_t size;      /* +0x08 */
    uint32_t capacity;  /* +0x0C */

    explicit ReadNameSlot(uint8_t flagByte = 0) : flag(flagByte), data(nullptr), size(0), capacity(0) {}
    ~ReadNameSlot() { Release(); }
    ReadNameSlot(const ReadNameSlot &) = delete;
    ReadNameSlot &operator=(const ReadNameSlot &) = delete;

    /* the cleanup of +0x04 used by the original (data is null: nothing to do) */
    void Release()
    {
        if (data == nullptr) {
            return;
        }
        const uint8_t refs = data[-1];
        if (refs == 0 || refs == 0xFF) {
            ReleaseBlock(data - 1);
        } else {
            data[-1] = static_cast<uint8_t>(refs - 1);
        }
        data = nullptr;
        size = 0;
        capacity = 0;
    }

    /* Release, then a fresh flag (the loops of 0x58BA50 and 0x58C1D0 reuse one slot) */
    void Reset(uint8_t flagByte)
    {
        Release();
        flag = flagByte;
    }

    /* the byte the original keeps in +0x00: the low byte of the reader pointer it was given */
    static uint8_t FlagFromReader(const TextLineReader *reader)
    {
        return static_cast<uint8_t>(reinterpret_cast<uintptr_t>(reader) & 0xFFu);
    }

    /* operator delete (0x5AFEF6, cdecl, one argument: the block) */
    static void ReleaseBlock(void *block);
};

static_assert(offsetof(ReadNameSlot, flag) == 0x00, "flag");
static_assert(offsetof(ReadNameSlot, data) == 0x04, "data");
static_assert(offsetof(ReadNameSlot, size) == 0x08, "size");
static_assert(offsetof(ReadNameSlot, capacity) == 0x0C, "capacity");
static_assert(sizeof(ReadNameSlot) == 0x10, "ReadNameSlot");

/* 0x58AE20 (ReadName, thiscall, the reader in ecx, one argument: the slot; ret 4; bool in al): rebuilt as NameToken::ReadName;
 * the callers here still reach it by address (the hook sends that address to the rebuilt code) */
bool CallReadName(TextLineReader *reader, ReadNameSlot *out);

/* 0x58AEE0 (ReadNmtoken, thiscall, the reader in ecx, one argument: the slot; ret 4; bool in al): rebuilt as NameToken::ReadNmtoken */
bool CallReadNmtoken(TextLineReader *reader, ReadNameSlot *out);

} // namespace xml
} // namespace io

#endif
