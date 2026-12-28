/* engine/ExeImage.cpp - rewrites the dwords of EXE_ADDRESS (ExeImage.hpp) to addresses of the running game. */
#include <windows.h>

#include "engine/ExeImage.hpp"

namespace {
struct AddressPair {
    uint32_t reference; /* in 2.50.1516 */
    uint32_t other;
};
#include "engine/versions/Gold1508.inc"

constexpr uint32_t kReferenceStamp = 0x3F8BE5BB; /* TimeDateStamp of 2.50.1516 */
constexpr uintptr_t kFirstSection = 0x401000;    /* below it the PE headers, at the same place in every build */
constexpr uintptr_t kDataStart = 0x5C1000;       /* .rdata and .data, behind the code */
}

/* gives every exe address a place inside the DLL (uninitialised, so it costs no file size); holds no data */
uint8_t S4R_ExeImage[engine::kExeImageSize];

/* lets tools/checksplit.py find the array in the linked DLL: a marker, then its address */
extern "C" __attribute__((used)) const uintptr_t S4R_ExeImageMarker[3] = {0x45345253 /* "SR4E" */, 0x72616D6B /* "kmar" */,
                                                                        reinterpret_cast<uintptr_t>(S4R_ExeImage)};

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace {

bool               gReference;
const AddressPair *gPairs;
size_t             gPairCount;
size_t             gUnresolved;

void SelectBuild()
{
    const uint8_t          *base = reinterpret_cast<const uint8_t *>(GetModuleHandleA(nullptr));
    const IMAGE_DOS_HEADER *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
    const DWORD stamp = reinterpret_cast<const IMAGE_NT_HEADERS *>(base + dos->e_lfanew)->FileHeader.TimeDateStamp;
    gReference = stamp == kReferenceStamp;
    if (stamp == kStamp_3DE21761) {
        gPairs = kPairs_3DE21761;
        gPairCount = sizeof kPairs_3DE21761 / sizeof kPairs_3DE21761[0];
    }
}

/* the last pair at or below address; null if there is none */
const AddressPair *PairBelow(uintptr_t address)
{
    size_t low = 0, high = gPairCount;
    while (low < high) {
        const size_t middle = (low + high) / 2;
        if (gPairs[middle].reference <= address)
            low = middle + 1;
        else
            high = middle;
    }
    return low ? &gPairs[low - 1] : nullptr;
}

/* the address in the running game of an address of 2.50.1516, or 0 if it is not known there. An address close behind a
   listed one is that one plus a member offset the compiler folded into it. Data between two listed addresses that moved
   by the same distance is taken to have moved with them (inferred, not matched). */
uintptr_t Translate(uintptr_t address)
{
    if (gReference || address < kFirstSection)
        return address;
    const AddressPair *pair = PairBelow(address);
    if (!pair)
        return 0;
    if (address - pair->reference >= 0x400) {
        const AddressPair *above = pair + 1;
        if (address < kDataStart || above == gPairs + gPairCount ||
            above->other - above->reference != pair->other - pair->reference)
            return 0;
    }
    return pair->other + (address - pair->reference);
}

/* where S4R_ExeImage lies; code cannot name it after the patch */
uint8_t *volatile gPlaceholder;

/* a direct call or jump to an exe address lands on a privileged instruction (hlt) in the array; a debugger passes that on: put the jump there and run it */
LONG CALLBACK RedirectExeCall(EXCEPTION_POINTERS *pointers)
{
    if (pointers->ExceptionRecord->ExceptionCode != EXCEPTION_PRIV_INSTRUCTION)
        return EXCEPTION_CONTINUE_SEARCH;
    uint8_t *at = static_cast<uint8_t *>(pointers->ExceptionRecord->ExceptionAddress);
    const uintptr_t offset = static_cast<uintptr_t>(at - gPlaceholder);
    if (offset >= engine::kExeImageSize - 5)
        return EXCEPTION_CONTINUE_SEARCH;
    const uintptr_t target = Translate(engine::kExeImageBase + offset);
    if (!target)
        return EXCEPTION_CONTINUE_SEARCH;
    const uint32_t distance = target - (reinterpret_cast<uintptr_t>(at) + 5);
    /* the opcode last: another thread sees either the hlt or the whole jump */
    for (int i = 0; i < 4; ++i)
        at[1 + i] = static_cast<uint8_t>(distance >> (8 * i));
    *static_cast<volatile uint8_t *>(at) = 0xE9;
    FlushInstructionCache(GetCurrentProcess(), at, 5);
    pointers->ContextRecord->Eip = reinterpret_cast<DWORD>(at);
    return EXCEPTION_CONTINUE_EXECUTION;
}

struct ExeImagePatch {
    ExeImagePatch()
    {
        SelectBuild();
        uint8_t                *module = reinterpret_cast<uint8_t *>(&__ImageBase);
        const IMAGE_NT_HEADERS *headers = reinterpret_cast<const IMAGE_NT_HEADERS *>(module + __ImageBase.e_lfanew);
        const IMAGE_DATA_DIRECTORY &directory = headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
        /* volatile: the loop rewrites relocated dwords, its own reference to the array among them */
        volatile uintptr_t start = reinterpret_cast<uintptr_t>(S4R_ExeImage);
        /* everything that names the array must run before the loop below, which turns such references into the exe's */
        gPlaceholder = reinterpret_cast<uint8_t *>(start);
        DWORD oldProtection;
        VirtualProtect(gPlaceholder, engine::kExeImageSize, PAGE_EXECUTE_READWRITE, &oldProtection);
        for (size_t i = 0; i < engine::kExeImageSize; ++i)
            gPlaceholder[i] = 0xF4;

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
                const uintptr_t translated = Translate(engine::kExeImageBase + offset);
                if (translated)
                    *site = translated;
                else
                    ++gUnresolved; /* stays in the array: reading it gives hlt bytes, calling it is logged as a fault */
                VirtualProtect(site, sizeof *site, protection, &protection);
            }
            cursor += block->SizeOfBlock;
        }
        AddVectoredExceptionHandler(1, RedirectExeCall);
        FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    }
};

/* first of all initialisers: others may already read an address */
__attribute__((init_priority(101))) ExeImagePatch gExeImagePatch;

} // namespace

engine::ExeBuild engine::RunningExeBuild()
{
    return gReference ? ExeBuild::Reference : gPairCount ? ExeBuild::Mapped : ExeBuild::Unknown;
}

uintptr_t engine::ResolveExeAddress(uintptr_t address)
{
    if (gReference)
        return address;
    const AddressPair *pair = PairBelow(address);
    return pair && pair->reference == address ? pair->other : 0;
}

size_t engine::UnresolvedExeAddresses() { return gUnresolved; }

bool engine::IsPendingRedirect(const EXCEPTION_RECORD *record)
{
    return record->ExceptionCode == EXCEPTION_PRIV_INSTRUCTION &&
           reinterpret_cast<uintptr_t>(record->ExceptionAddress) - reinterpret_cast<uintptr_t>(gPlaceholder) < engine::kExeImageSize &&
           Translate(engine::kExeImageBase + (reinterpret_cast<uintptr_t>(record->ExceptionAddress) -
                                              reinterpret_cast<uintptr_t>(gPlaceholder))) != 0;
}
