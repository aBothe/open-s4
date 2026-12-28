/* engine/ExeImage.cpp - rewrites the dwords of EXE_ADDRESS (ExeImage.hpp) to addresses of the running game. */
#include <windows.h>

#include "engine/ExeImage.hpp"

/* never read or written: it only gives every exe address a place inside the DLL (uninitialised, so it costs no file size) */
uint8_t S4R_ExeImage[engine::kExeImageSize];

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace {

/* the address in the running game of an address of 2.50.1516; the only build supported so far */
uintptr_t Translate(uintptr_t address) { return address; }

struct ExeImagePatch {
    ExeImagePatch()
    {
        uint8_t                *module = reinterpret_cast<uint8_t *>(&__ImageBase);
        const IMAGE_NT_HEADERS *headers = reinterpret_cast<const IMAGE_NT_HEADERS *>(module + __ImageBase.e_lfanew);
        const IMAGE_DATA_DIRECTORY &directory = headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
        /* volatile: the loop rewrites relocated dwords, its own reference to the array among them */
        volatile uintptr_t start = reinterpret_cast<uintptr_t>(S4R_ExeImage);

        const uint8_t *cursor = module + directory.VirtualAddress;
        const uint8_t *end = cursor + directory.Size;
        while (cursor < end) {
            const IMAGE_BASE_RELOCATION *block = reinterpret_cast<const IMAGE_BASE_RELOCATION *>(cursor);
            if (block->SizeOfBlock == 0)
                break;
            const WORD *entry = reinterpret_cast<const WORD *>(block + 1);
            const WORD *last = reinterpret_cast<const WORD *>(cursor + block->SizeOfBlock);
            for (; entry < last; ++entry) {
                if ((*entry >> 12) != IMAGE_REL_BASED_HIGHLOW)
                    continue;
                uintptr_t *site = reinterpret_cast<uintptr_t *>(module + block->VirtualAddress + (*entry & 0xFFF));
                const uintptr_t offset = *site - start;
                if (offset >= engine::kExeImageSize)
                    continue;
                DWORD protection;
                VirtualProtect(site, sizeof *site, PAGE_EXECUTE_READWRITE, &protection);
                *site = Translate(engine::kExeImageBase + offset);
                VirtualProtect(site, sizeof *site, protection, &protection);
            }
            cursor += block->SizeOfBlock;
        }
        FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    }
};

/* first of all initialisers: others may already read an address */
__attribute__((init_priority(101))) ExeImagePatch gExeImagePatch;

} // namespace
