/**
 * @file CLibraryArchive_Write.cpp
 * @brief io::archive::CLibraryArchive: the file writer of the library archive (see CLibraryArchive.hpp)
 * @details
 *   WriteFileRecord (0x59CCF0, thiscall, four stack arguments, ret 0x10) is the library writer's per-file step. The object is
 *   the archive (ECX; the caller's list heads at +4 and +8 are the archive's). It opens the file read-only (CreateFileA,
 *   shared read, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL) and returns 6 when that fails. With bit 0 of state->flags set the
 *   file is packed to dest by PackToHandle (bit 1 selects the encryption); a failed pack returns 6 and leaves the file open,
 *   as the original does. Otherwise the file is copied: a buffer of max(readSize, 0x4000) bytes is allocated (the compare
 *   is signed), each read asks for readSize bytes, each read block is written to dest (a short write gives 5), and the
 *   copy ends at the first empty read (state->count is incremented) or at a failed read (6). The checksum is zeroed at the end
 *   of a copy. The source is closed after a copy and after a packed file.
 *   PackToHandle (0x59CE80) creates the encoder state (0x5891C0), reads the source size, allocates the input (size bytes)
 *   and the output (the packed bound 0x5891E0), reads the whole source, packs it (the encoder's Block, reached through the
 *   wrapper 0x5891F0), encrypts it with the archive key when the low byte of `encrypt` is set (0x59E910), stores the record
 *   checksum (0x59EA20 = S4R_RecordChecksum) into *checksum, and writes the packed bytes. When the write is complete the
 *   encoder and both buffers are freed. A failed read or short write returns 0 with them left allocated, as the original.
 *   The object of PackToHandle is not read by the original.
 */
#include "s4.h"
#include "io/archive/CLibraryArchive.hpp"
#include "io/CMapFile.hpp"
#include "io/Cipher.hpp"
#include "io/PackedEncoder.hpp"
#include "util/GameHeap.hpp"
#include "Win32Imports.h"

using io::archive::CLibraryArchive;
using io::archive::SArchiveWriteState;

static_assert(offsetof(SArchiveWriteState, written) == 0x00, "SArchiveWriteState::written");
static_assert(offsetof(SArchiveWriteState, total) == 0x08, "SArchiveWriteState::total");
static_assert(offsetof(SArchiveWriteState, count) == 0x10, "SArchiveWriteState::count");
static_assert(offsetof(SArchiveWriteState, flags) == 0x18, "SArchiveWriteState::flags");
static_assert(offsetof(SArchiveWriteState, lastWritten) == 0x1C, "SArchiveWriteState::lastWritten");
static_assert(offsetof(SArchiveWriteState, checksum) == 0x20, "SArchiveWriteState::checksum");
static_assert(sizeof(SArchiveWriteState) == 0x24, "SArchiveWriteState size");

/* 0x59ce80 */
uint32_t CLibraryArchive::PackToHandle(void *dest, void *src, uint32_t *checksum, uint32_t encrypt)
{
    /* the encoder first (0x5891C0), then the size of the source */
    io::PackedEncoder *encoder = io::PackedEncoder::New();
    uint32_t size = winapi::kernel32::GetFileSize(src, nullptr);

    /* the output bound (0x5891E0), then the input (size bytes) and the output buffers */
    uint32_t bound = S4R_PackedBound(size);
    uint8_t *in = util::NewBytes<uint8_t>(size);
    uint8_t *out = util::NewBytes<uint8_t>(bound);

    uint32_t read = 0;
    winapi::kernel32::ReadFile(src, in, size, &read, nullptr);
    if (read != size)
        return 0;

    uint32_t packed = encoder->Block(out, in, read);

    /* only the low byte of the flag argument is tested by the original */
    if (static_cast<uint8_t>(encrypt) != 0)
        S4R_ArchiveDecrypt(out, static_cast<int>(packed));

    *checksum = S4R_RecordChecksum(out, packed);

    uint32_t written = 0;
    winapi::kernel32::WriteFile(dest, out, packed, &written, nullptr);
    if (written != packed)
        return 0;

    io::PackedEncoder::Delete(encoder);
    game_delete(in);
    game_delete(out);
    return packed;
}

/* 0x59ccf0 */
int CLibraryArchive::WriteFileRecord(const char *path, void *dest, uint32_t readSize, SArchiveWriteState *state)
{
    void *src = winapi::kernel32::CreateFileA(path, 0x80000000u, 1, nullptr, 3, 0x80, nullptr);
    if (src == reinterpret_cast<void *>(-1))
        return 6;

    if ((state->flags & 1) != 0) {
        /* packed: bit 1 of the flags selects the encryption; a failed pack returns without closing the file */
        uint32_t stored = PackToHandle(dest, src, &state->checksum, (state->flags & 2) != 0 ? 1u : 0u);
        if (stored == 0)
            return 6;
        state->written = stored;
        state->lastWritten = stored;
        state->total += stored;
        state->count += 1;
        winapi::kernel32::CloseHandle(src);
        return 0;
    }

    /* copy: the buffer is at least 0x4000 bytes (the size compare is signed, as the original's jge); the reads ask for readSize */
    int32_t blockSize = static_cast<int32_t>(readSize) >= 0x4000 ? static_cast<int32_t>(readSize) : 0x4000;
    uint8_t *buffer = util::NewBytes<uint8_t>(static_cast<size_t>(blockSize));
    state->written = 0;
    state->lastWritten = 0;

    int result = 6;
    uint32_t read = 0;
    if (winapi::kernel32::ReadFile(src, buffer, readSize, &read, nullptr) != 0) {
        for (;;) {
            if (read == 0) {
                result = 0;
                state->count += 1;
                break;
            }
            uint32_t written = 0;
            winapi::kernel32::WriteFile(dest, buffer, read, &written, nullptr);
            if (written < read) {
                result = 5;
                break;
            }
            state->written += written;
            state->lastWritten += written;
            state->total += written;
            if (winapi::kernel32::ReadFile(src, buffer, readSize, &read, nullptr) == 0)
                break;
        }
    }

    state->checksum = 0;
    game_delete(buffer);
    winapi::kernel32::CloseHandle(src);
    return result;
}

/* the hook entry points, declared in the header inside io::archive */
namespace io {
namespace archive {

uint32_t CC_THISCALL S4R_CLibraryArchive_PackToHandle(CLibraryArchive *self, void *dest, void *src, uint32_t *checksum, uint32_t encrypt)
{
    const uint32_t stored = self->PackToHandle(dest, src, checksum, encrypt);
    S4R_NO_TAIL_JUMP();
    return stored;
}

int CC_THISCALL S4R_CLibraryArchive_WriteFileRecord(CLibraryArchive *self, const char *path, void *dest, uint32_t readSize, SArchiveWriteState *state)
{
    const int result = self->WriteFileRecord(path, dest, readSize, state);
    S4R_NO_TAIL_JUMP();
    return result;
}

}
}
