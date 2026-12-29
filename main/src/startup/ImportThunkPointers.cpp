#include "startup/ImportThunkPointers.hpp"
#include "s4.h"

namespace {

struct Range {
    uint32_t start;
    uint32_t end;

    bool Holds(uint32_t address, uint32_t size) const { return address >= start && address <= end - size; }
};

/* the address of a "jmp dword ptr [slot]" (FF 25) in the code section with its slot in the import address table; the
   same bytes can occur inside another instruction, then the slot is not one */
bool IsImportThunk(uint32_t address, const Range &text, const Range &importAddresses)
{
    return text.Holds(address, 6) && *reinterpret_cast<const uint16_t *>(address) == 0x25FF &&
           importAddresses.Holds(*reinterpret_cast<const uint32_t *>(address + 2), 4);
}

} // namespace

void startup::RedirectImportThunkPointers()
{
    const uint8_t *const image = reinterpret_cast<const uint8_t *>(0x00400000u);
    const IMAGE_NT_HEADERS32 *const headers =
        reinterpret_cast<const IMAGE_NT_HEADERS32 *>(image + reinterpret_cast<const IMAGE_DOS_HEADER *>(image)->e_lfanew);
    const IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(headers);
    const Range text = {0x00400000u + section->VirtualAddress, 0x00400000u + section->VirtualAddress + section->Misc.VirtualSize};
    const IMAGE_DATA_DIRECTORY &directory = headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IAT];
    const Range importAddresses = {0x00400000u + directory.VirtualAddress, 0x00400000u + directory.VirtualAddress + directory.Size};
    for (unsigned i = 0; i < headers->FileHeader.NumberOfSections; i++, section++) {
        const bool isData = __builtin_memcmp(section->Name, ".rdata", 6) == 0 || __builtin_memcmp(section->Name, ".data", 5) == 0;
        if (!isData)
            continue;
        uint32_t *const first = reinterpret_cast<uint32_t *>(0x00400000u + section->VirtualAddress);
        const size_t count = (section->SizeOfRawData < section->Misc.VirtualSize ? section->SizeOfRawData : section->Misc.VirtualSize) / 4;
        for (uint32_t *value = first; value != first + count; ++value) {
            if (!IsImportThunk(*value, text, importAddresses))
                continue;
            const uint32_t slot = *reinterpret_cast<const uint32_t *>(*value + 2);
            DWORD protection;
            VirtualProtect(value, 4, PAGE_READWRITE, &protection);
            *value = *reinterpret_cast<const uint32_t *>(slot);
            VirtualProtect(value, 4, protection, &protection);
        }
    }
}
