/*
 * PeResourceFile.cpp - see PeResourceFile.hpp.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/PeResourceFile.hpp"

namespace engine::gfxengine {

namespace {

/* the high bit of a directory entry's words: a named entry, or an offset to a sub-directory */
constexpr uint32_t kHighBit = 0x80000000u;

} /* namespace */

bool PeResourceFile::Open(const char *path)
{
    const HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    const DWORD size = GetFileSize(file, nullptr);
    uint8_t *buffer = size == INVALID_FILE_SIZE ? nullptr : static_cast<uint8_t *>(HeapAlloc(GetProcessHeap(), 0, size));
    DWORD read = 0;
    const bool complete = buffer != nullptr && ReadFile(file, buffer, size, &read, nullptr) && read == size;
    CloseHandle(file);
    if (!complete)
        return false;
    bytes = buffer;
    length = size;

    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(bytes);
    if (length < sizeof *dos || dos->e_magic != IMAGE_DOS_SIGNATURE ||
        static_cast<uint32_t>(dos->e_lfanew) + sizeof(IMAGE_NT_HEADERS32) > length)
        return false;
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS32 *>(bytes + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE)
        return false;
    const IMAGE_DATA_DIRECTORY &directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_RESOURCE];
    resources = AtAddress(directory.VirtualAddress, directory.Size);
    resourcesSize = directory.Size;
    return resources != nullptr;
}

const uint8_t *PeResourceFile::AtAddress(uint32_t address, uint32_t size) const
{
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(bytes);
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS32 *>(bytes + dos->e_lfanew);
    const IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++, section++) {
        if (address < section->VirtualAddress || address - section->VirtualAddress + size > section->SizeOfRawData)
            continue;
        const uint32_t at = section->PointerToRawData + (address - section->VirtualAddress);
        return at + size <= length ? bytes + at : nullptr;
    }
    return nullptr;
}

uint32_t PeResourceFile::Entry(uint32_t offset, const uint16_t *id) const
{
    if (offset + sizeof(IMAGE_RESOURCE_DIRECTORY) > resourcesSize)
        return 0;
    const auto *directory = reinterpret_cast<const IMAGE_RESOURCE_DIRECTORY *>(resources + offset);
    const unsigned count = directory->NumberOfNamedEntries + directory->NumberOfIdEntries;
    if (offset + sizeof *directory + count * sizeof(IMAGE_RESOURCE_DIRECTORY_ENTRY) > resourcesSize)
        return 0;
    const auto *words = reinterpret_cast<const uint32_t *>(directory + 1); /* name or id, then the offset */
    for (unsigned i = 0; i < count; i++)
        if (id == nullptr || words[2 * i] == *id)
            return words[2 * i + 1];
    return 0;
}

const uint8_t *PeResourceFile::Find(uint16_t type, uint16_t id, uint32_t &size) const
{
    if (resources == nullptr)
        return nullptr;
    const uint32_t ids = Entry(0, &type);
    if ((ids & kHighBit) == 0)
        return nullptr;
    const uint32_t languages = Entry(ids & ~kHighBit, &id);
    if ((languages & kHighBit) == 0)
        return nullptr;
    const uint32_t data = Entry(languages & ~kHighBit, nullptr);
    if (data == 0 || (data & kHighBit) != 0 || data + sizeof(IMAGE_RESOURCE_DATA_ENTRY) > resourcesSize)
        return nullptr;
    const auto *entry = reinterpret_cast<const IMAGE_RESOURCE_DATA_ENTRY *>(resources + data);
    size = entry->Size;
    return AtAddress(entry->OffsetToData, entry->Size);
}

} // namespace engine::gfxengine
