/**
 * @file CRandomMaps.cpp
 * @brief CRandomMaps: the exe's vtable slots 0 to 16 (0x4F1E00, 0x4F1DC0, 0x4F1EE0, 0x4F1DA0, 0x4F2220, 0x4F1F10, 0x4F2370,
 *        0x4F2240, 0x4F26B0, 0x4F2450, 0x4F2B60, 0x4F2970, 0x4F26F0, 0x4F2C20, 0x4F2F30, 0x4F2F40, 0x4F1D80) as C++ virtuals.
 */

/*
 * CRandomMaps.cpp - the methods of CRandomMaps. The field names are guesses.
 */
#include "s4.h"
#include "CRandomMaps.hpp"
#include "io/CMapFile.hpp"
#include "game/CMapGeneratorHost.hpp"
#include "engine/mapgenerator/RebuiltMapGenerator.hpp"
#include "engine/mapgenerator/RandomMapParams.hpp"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"

#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* MSVCP60 and MSVCRT imports used by the string slots (msvc6_string.h has the rest) */
/* substr(off, count) of MSVCP60: the result goes to the first stack argument (the hidden return buffer), thiscall */
/* std::operator+(const std::string &, const std::string &) at 0x5B00C4 (a jump to MSVCP60): cdecl, the return buffer first */
#define S4R_OperatorPlus    msvc6::OperatorPlusString

namespace {

/* strlen of a NUL-terminated string (the original uses repne scasb) */
uint32_t StrLen(const char *s)
{
    uint32_t n = 0;
    while (s[n] != 0)
        ++n;
    return n;
}

/* a std::string set to text the way the original's temporaries are: _Tidy(false), _Grow(n, true), the copy, _Eos(n) */
void InitFromText(msvc6::MsvcString *s, const char *text)
{
    s->InitEmpty();
    const uint32_t n = StrLen(text);
    if (MSVCP60_Grow(s, n, true)) {
        __builtin_memcpy(s->ptr, text, n);
        msvcp_string_eos(s, n);
    }
}

/* the 32-bit value sign-extended to 64 bits (cdq after a 32-bit result) */
int64_t SignExtend32(uint32_t x)
{
    return static_cast<int64_t>(static_cast<int32_t>(x));
}

/* The vtable slot `slot` of the object at `obj`, as a code address (the object's first dword is its vtable). Used for the
   objects that are not converted yet (the CMapFile). */
void *VirtualSlot(const void *obj, uint32_t slot)
{
    const uintptr_t vtableAddress = *reinterpret_cast<const uintptr_t *>(obj);
    return reinterpret_cast<void *const *>(vtableAddress)[slot];
}

/* The char pointer at +4 of a string-like object (its +8 dword is the length). */
const char *StringPointerAt4(const void *s)
{
    return *reinterpret_cast<const char *const *>(reinterpret_cast<const uint8_t *>(s) + 4);
}

/* Test aid for the map generator (it replaces MapGenerator.dll): with S4REBUILD_TRACEMAPGEN set, logs an FNV-1a hash of a block the generator
   read or wrote, so two runs (for example with a build that still calls the original DLL) can be compared. */
void TraceMapGen(const char *what, const void *data, uint32_t size)
{
    char value[8];
    if (data == nullptr || GetEnvironmentVariableA("S4REBUILD_TRACEMAPGEN", value, sizeof(value)) == 0)
        return;
    const uint8_t *const bytes = static_cast<const uint8_t *>(data);
    uint32_t hash = 0x811C9DC5u;
    for (uint32_t i = 0; i < size; ++i)
        hash = (hash ^ bytes[i]) * 0x01000193u;
    S4R_Log("mapgen %s: %u bytes, hash %08X", what, size, hash);
}

/* Test aid: S4REBUILD_MAPGENSEED=<number> replaces the random seed (dword 1 of the parameter block), so two runs of the
   generator can be compared. */
void OverrideMapGenSeed(void *params)
{
    char value[16];
    const uint32_t length = GetEnvironmentVariableA("S4REBUILD_MAPGENSEED", value, sizeof(value));
    if (length == 0 || length >= sizeof(value))
        return;
    uint32_t seed = 0;
    for (uint32_t i = 0; i < length && value[i] >= '0' && value[i] <= '9'; ++i)
        seed = seed * 10 + static_cast<uint32_t>(value[i] - '0');
    static_cast<uint32_t *>(params)[1] = seed;
}

} // namespace

/* 0x4F1D60 (thiscall, no arguments; ret 0): the static initializer's part. The object is constructed in place at its fixed
 * address by the startup thunk S4R_CRandomMaps_InitializeFields. */
CRandomMaps::CRandomMaps()
{
    isInitialized = 0;
    mapGeneratorHost = 0;
    previewBuffer = 0;
    mapFile = 0;
}

/* 0x4F1E00 (thiscall, one argument: params; ret 4; slot 0). The EH frame of the original is not reproduced: its
 * FuncInfo (0x6173B8) has two unwind states for the partly built objects and no try block. The host constructor 0x4F1640 returns its
 * object (both of its exits leave this in eax). The CMapFile constructor returns its object too (it is rebuilt: the thunk
 * S4R_CMapFile_ctor, the same as 0x403810). The function returns nothing: the original leaves whatever CreatePreview put
 * in eax, and no caller can use it. */
void CRandomMaps::Init(void *params)
{
    ReleaseOwned();
    isInitialized = 1;
    OverrideMapGenSeed(params);

    void *const hostMemory = game_new(0x140);
    CMapGeneratorHost *host = nullptr;
    if (hostMemory != nullptr)
        host = new (hostMemory) CMapGeneratorHost(params);
    mapGeneratorHost = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(host));

    void *const buffer = game_new(0xC800);
    previewBuffer = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(buffer));

    void *const mapFileMemory = game_new(0x47C);
    io::CMapFile *newMapFile = nullptr;
    if (mapFileMemory != nullptr)
        newMapFile = S4R_CMapFile_ctor(static_cast<io::CMapFile *>(mapFileMemory), 0);
    mapFile = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(newMapFile));

    /* InitRandomMap(host, params) and then CreatePreview(host, buffer, 0xA0) (exports of MapGenerator.dll in the original) */
    TraceMapGen("params", params, 0x2E * 4);
    engine::mapgenerator::RebuiltMapGenerator::InitRandomMap(host, static_cast<engine::mapgenerator::RandomMapParams *>(params));
    engine::mapgenerator::RebuiltMapGenerator::CreatePreview(host, static_cast<uint16_t *>(buffer), 0xA0);
    TraceMapGen("preview", buffer, 0xC800);

    /* the flag byte at +4 of the CMapFile is set to 1 by 0x4043D0 (S4R_CMapFile_SetClosedFlag; thiscall, no arguments; ret 0) */
    S4R_CMapFile_SetClosedFlag(reinterpret_cast<io::CMapFile *>(static_cast<uintptr_t>(mapFile)));
}

/* 0x4F1D80 (thiscall, one argument: the flags; ret 4; slot 16): runs the cleanup, then the object is deleted when bit 0 of the
 * flags is set. Returns this. */
CRandomMaps *CRandomMaps::ScalarDeletingDtor(uint32_t flags)
{
    ReleaseOwned();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

/* 0x4F1DC0 (thiscall, no arguments; ret 0; slot 1) */
void CRandomMaps::ReleaseOwned()
{
    isInitialized = 0;
    if (mapGeneratorHost != 0) {
        /* the host's scalar deleting destructor (slot 9 of its interface) with flag 1 (0x4F1730) */
        reinterpret_cast<CMapGeneratorHost *>(static_cast<uintptr_t>(mapGeneratorHost))->ScalarDeletingDtor(1);
        mapGeneratorHost = 0;
    }
    if (previewBuffer != 0) {
        OPERATOR_DELETE(reinterpret_cast<void *>(static_cast<uintptr_t>(previewBuffer)));
        previewBuffer = 0;
    }
    if (mapFile != 0) {
        void *const obj = reinterpret_cast<void *>(static_cast<uintptr_t>(mapFile));
        /* the object's vtable slot 0 with flag 1: its destructor (CMapFile is not converted yet) */
        ((void (CC_THISCALL *)(void *, uint32_t))VirtualSlot(obj, 0))(obj, 1);
        mapFile = 0;
    }
}

/* 0x4F1EE0 (thiscall, no arguments; ret 0; slot 2): the host at +0x08 is passed to the map generator
 * (GenerateRandomMap; the original calls MapGenerator.dll through the import slot 0x5C17D8); then the host's method WriteBlocks (0x4F1C60) runs with the dword at +0x10 (its result is not read). */
bool CRandomMaps::RunGenerator()
{
    if (isInitialized == 0)
        return false;
    CMapGeneratorHost *const host = reinterpret_cast<CMapGeneratorHost *>(static_cast<uintptr_t>(mapGeneratorHost));
    engine::mapgenerator::RebuiltMapGenerator::GenerateRandomMap(host);
    const CMapGeneratorHost &generated = *host;
    TraceMapGen("cells138", generated.cells138, static_cast<uint32_t>(generated.cellCount) * 4);
    TraceMapGen("cells13C", generated.cells13C, static_cast<uint32_t>(generated.cellCount) * 4);
    /* the rest that WriteBlocks saves: the sub-block at +0xC4 (with the start positions) and the six dwords at +0x120 */
    TraceMapGen("blocks", &generated.subBlockSize, 0x138 - 0xC4);
    host->WriteBlocks(reinterpret_cast<io::CMapFile *>(static_cast<uintptr_t>(mapFile)));
    return true;
}

/* 0x4F2220 (thiscall, two arguments: a, s; ret 8; slot 4): the char pointer at s+4 (the empty string when it is 0) is passed to
 * ParseSettings (slot 5) of this, together with a. Returns the result of that call. */
uint32_t CRandomMaps::ForwardToSlot5(void *a, const void *s)
{
    const char *p = StringPointerAt4(s);
    if (p == nullptr)
        p = msvc6::StringOps<char>::Nullstr();
    return ParseSettings(static_cast<Settings *>(a), p) ? 1u : 0u;
}

/* 0x4F26B0 (thiscall, two arguments: s, b; ret 8; slot 8): the length at s+8 decides the pointer. 0 gives a null
 * pointer; otherwise the char pointer at s+4, or the empty string when that pointer is 0. ParseMapName (slot 9) of this is
 * called with (pointer, b) and its result is returned. */
uint32_t CRandomMaps::Slot8(const void *s, uint32_t b)
{
    const uint32_t length = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(s) + 8);
    const char *p = nullptr;
    if (length != 0) {
        p = StringPointerAt4(s);
        if (p == nullptr)
            p = msvc6::StringOps<char>::Nullstr();
    }
    return ParseMapName(p, reinterpret_cast<msvc6::MsvcString *>(static_cast<uintptr_t>(b))) ? 1u : 0u;
}

/* 0x4F2F30 (thiscall, no arguments; ret 0; slot 14) */
uint32_t CRandomMaps::ReturnDword0CIfFlag04()
{
    if (isInitialized == 0)
        return 0;
    return previewBuffer;
}

/* 0x4F2F40 (thiscall, no arguments; ret 0; slot 15). The +0xC4 is a plain offset added to the value of +0x08. */
uint32_t CRandomMaps::ReturnDword08Plus0xC4IfFlag04()
{
    if (isInitialized == 0 || mapGeneratorHost == 0)
        return 0;
    return mapGeneratorHost + 0xC4;
}

/* 0x4F1DA0 (thiscall, no stack argument; slot 3) */
uint32_t CRandomMaps::ReturnDword10()
{
    return mapFile;
}

/* 0x4F1F10 (stdcall, two arguments: out, name; ret 8; slot 5; the object is not read). The name is copied (at most 0x3FF
 * characters) and upper-cased. The eight characters are base-32 digits, the first one least significant: a character below 'A'
 * (signed compare) is taken as c - 0x30, any other as c - 0x37 (so 'A' is 10). The 40-bit value V is then split into the fields:
 *   +0x20 = (V & 7) + 1                  1..8
 *   +0x10 = (((V >> 3) & 3) + 1) * 5     5, 10 or 15 valid
 *   +0x08 = (((V >> 5) & 0xF) + 4) << 6  256..1024 valid
 *   +0x0C = (((V >> 11) & 0xF) + 1) * 10 10..90 valid (multiple of 10)
 *   +0x14 = (V >> 9) & 3
 *   +0x04 = (V >> 15) & 0xFFFFF          0..999999 valid
 * and the eighth character must be '0'. Returns false (out all zero) when a field is out of range. */
bool CRandomMaps::DecodeSettingsCode(Settings *out, const char *name)
{
    if (out == nullptr)
        return false;
    __builtin_memset(out, 0, sizeof(Settings));

    char buf[0x400];
    crt_strncpy(buf, name, 0x3FF);
    buf[0x3FF] = 0;
    crt_strupr(buf);

    uint64_t v = 0;
    for (uint32_t i = 0; i < 8; ++i) {
        const int8_t c = static_cast<int8_t>(buf[i]);
        const uint8_t digit = static_cast<uint8_t>(c < 0x41 ? static_cast<uint8_t>(c) + 0xD0u : static_cast<uint8_t>(c) + 0xC9u);
        v += static_cast<uint64_t>(static_cast<int64_t>(static_cast<int8_t>(digit))) << (5 * i);
    }

    const uint32_t f20 = static_cast<uint32_t>(v & 7u) + 1u;
    const uint32_t f10 = ((static_cast<uint32_t>(v >> 3) & 3u) + 1u) * 5u;
    const uint32_t f08 = ((static_cast<uint32_t>(v >> 5) & 0xFu) + 4u) << 6;
    const uint32_t f0C = ((static_cast<uint32_t>(v >> 11) & 0xFu) + 1u) * 10u;
    const uint32_t f14 = static_cast<uint32_t>(v >> 9) & 3u;
    const uint32_t f04 = static_cast<uint32_t>(v >> 15) & 0xFFFFFu;

    /* the range checks of the original (f20 and f14 can not leave their range) */
    bool valid = true;
    if (f10 < 1u || f10 > 15u)
        valid = false;
    if ((f08 & 0x8000003Fu) != 0u || static_cast<int32_t>(f08) > 0x400 || static_cast<int32_t>(f08) < 0x100)
        valid = false;
    if (static_cast<int32_t>(f0C) % 10 != 0 || static_cast<int32_t>(f0C) > 0x5A || static_cast<int32_t>(f0C) < 10)
        valid = false;
    if (static_cast<int32_t>(f04) < 0 || static_cast<int32_t>(f04) > 0xF423F)
        valid = false;
    if (buf[7] != '0')
        valid = false;
    if (!valid)
        return false;

    /* the original calls _strupr once more here (a no-op on the upper-cased text), then fills out */
    crt_strupr(buf);
    out->size = 0xB8;
    out->dword04 = f04;
    out->dword08 = f08;
    out->dword0C = f0C;
    out->dword10 = f10;
    out->dword14 = f14;
    out->dword20 = f20;
    for (uint32_t i = 0; i < 9; ++i)
        out->entries[i].head = 0x10;
    return true;
}

/* slot 5 (thiscall, two arguments; ret 8): the decoding without a this */
bool CRandomMaps::ParseSettings(Settings *out, const char *name)
{
    return DecodeSettingsCode(out, name);
}

/* 0x4F2370 (thiscall, two arguments: s, out; ret 8; slot 6). The code of s comes from slot 7 (EncodeSettings) of this into a
 * 0x400 byte buffer (the 8 characters and a NUL). Then the std::string out gets those characters: the same branches as the
 * inlined assign of MSVCP60 in the original (a shared buffer is copied, an empty string is tidied, a buffer whose reserve
 * is 0x1F or less and below the length is replaced). */
void CRandomMaps::FormatSettings(const Settings *s, msvc6::MsvcString *out)
{
    char buf[0x400];
    EncodeSettings(s, buf);
    buf[0x3FF] = 0;
    const uint32_t n = StrLen(buf);
    if (n > 0xFFFFFFFDu)
        msvcp_xlen();

    msvc6::MsvcString *const o = out;
    bool shared = false;
    if (o->ptr != nullptr) {
        const uint8_t cnt = *(reinterpret_cast<uint8_t *>(o->ptr) - 1);
        shared = cnt != 0 && cnt != 0xFF;
    }
    if (shared) {
        if (n == 0) {
            o->ReleaseShared();
            return;
        }
        msvcp_string_copy_buffer(o, n);
    } else {
        if (n == 0) {
            MSVCP60_Tidy(o, true);
            return;
        }
        if (!(o->res <= 0x1Fu && o->res >= n)) {
            MSVCP60_Tidy(o, true);
            msvcp_string_copy_buffer(o, n);
        }
    }
    __builtin_memcpy(o->ptr, buf, n);
    o->len = n;
    o->ptr[n] = 0;
}

/* 0x4F2240 (stdcall, two arguments: s, out; ret 8; slot 7). The 64-bit value V is the sum of
 *   ((a / 10) << 11) - 0x800,  ((b / 64) - 4) << 5,  ((c / 5) * 8) - 8,  (d & 3) << 9,  (g - 1),  h * 0x8000
 * (a = +0x0C, b = +0x08, c = +0x10, d = +0x14, g = +0x20, h = +0x04; the 32-bit parts wrap and are sign-extended). The
 * eight characters are the base-32 digits of V, least significant first: '0'-'9' for 0 to 9, 'A' for 10 up to 'V' for 31. */
char *CRandomMaps::EncodeSettingsCode(const Settings *s, char *out)
{
    if (out == nullptr)
        return out;
    if (s == nullptr) {
        out[0] = 0;
        return out;
    }

    const int32_t a = static_cast<int32_t>(s->dword0C);
    const int32_t b = static_cast<int32_t>(s->dword08);
    const int32_t c = static_cast<int32_t>(s->dword10);
    const uint32_t d = s->dword14;
    const uint32_t g = s->dword20;
    const int32_t h = static_cast<int32_t>(s->dword04);

    const uint64_t t1 = static_cast<uint64_t>(SignExtend32((static_cast<uint32_t>(a / 10) << 11) - 0x800u));
    const uint64_t t2 = static_cast<uint64_t>(SignExtend32(static_cast<uint32_t>(b / 64 - 4) << 5));
    const uint64_t t3 = static_cast<uint64_t>(SignExtend32(static_cast<uint32_t>(c / 5) * 8u - 8u));
    const uint64_t t4 = static_cast<uint64_t>(SignExtend32((d & 3u) << 9));
    const uint64_t t5 = static_cast<uint64_t>(SignExtend32(g - 1u));
    const uint64_t t6 = static_cast<uint64_t>(static_cast<int64_t>(h) * 0x8000);
    const uint64_t v = t1 + t2 + t3 + t4 + t5 + t6;

    for (uint32_t i = 0; i < 8; ++i) {
        const uint32_t digit = static_cast<uint32_t>((v >> (5 * i)) & 0x1Fu);
        out[i] = static_cast<char>(digit < 10u ? '0' + digit : 'A' + (digit - 10u));
    }
    out[8] = 0;
    return out;
}

/* slot 7 (thiscall, two arguments; ret 8): the encoding without a this */
char *CRandomMaps::EncodeSettings(const Settings *s, char *out)
{
    return EncodeSettingsCode(s, out);
}

/* 0x4F2450 (stdcall, two arguments: s, out; ret 8; slot 9). A string of two or more characters that starts with '<' and ends with
 * '>' gives out the text between them: the text is copied, the '>' is erased (its position is the last one). Any other s gives
 * out "random map". The result is the test on s. */
bool CRandomMaps::ParseMapNameText(const char *s, msvc6::MsvcString *out)
{
    bool ok = false;
    if (s != nullptr) {
        const uint32_t len = StrLen(s);
        ok = len >= 2 && s[0] == '<' && s[len - 1] == '>';
    }

    msvc6::MsvcString *const o = out;
    if (o == nullptr)
        return ok;

    if (!ok) {
        const char *const text = "random map";
        const uint32_t n = StrLen(text);
        if (msvcp_string_max_size(o) < n)
            msvcp_xlen();
        if (o->ptr != nullptr) {
            uint8_t *const count = reinterpret_cast<uint8_t *>(o->ptr) - 1;
            if (*count != 0 && *count != 0xFF) {
                if (n == 0) {
                    *count = static_cast<uint8_t>(*count - 1);
                    MSVCP60_Tidy(o, false);
                    return ok;
                }
                msvcp_string_copy_buffer(o, n);
                __builtin_memcpy(o->ptr, text, n);
                o->len = n;
                o->ptr[n] = 0;
                return ok;
            }
        }
        if (n == 0) {
            MSVCP60_Tidy(o, true);
            return ok;
        }
        if (!(o->res <= 0x1Fu && o->res >= n)) {
            MSVCP60_Tidy(o, true);
            msvcp_string_copy_buffer(o, n);
        }
        __builtin_memcpy(o->ptr, text, n);
        o->len = n;
        o->ptr[n] = 0;
        return ok;
    }

    /* the text between the brackets, copied into out */
    const char *const p = s + 1;
    const uint32_t n = StrLen(p);
    if (MSVCP60_Grow(o, n, true)) {
        __builtin_memcpy(o->ptr, p, n);
        o->len = n;
        o->ptr[n] = 0;
    }

    const uint32_t size = o->len;
    if (size == 0) {
        /* the original calls _Xlen here; it throws, so the rest is not reached (an empty out after a failed grow) */
        msvcp_xlen();
        return ok;
    }
    const uint32_t pos = size - 1;  /* the last character, the '>' */

    /* a shared buffer is detached: Tidy, then assign the old text again */
    if (o->ptr != nullptr) {
        const uint8_t count = *(reinterpret_cast<uint8_t *>(o->ptr) - 1);
        if (count != 0 && count != 0xFF) {
            char *const old = o->ptr;
            MSVCP60_Tidy(o, true);
            MSVCP60_Assign(o, old, StrLen(old));
        }
    }

    /* erase(pos, min(size - pos, npos)): the count is 1 */
    const uint32_t npos = MSVCP60_npos;
    const uint32_t count = o->len - pos;
    const uint32_t erase = count < npos ? count : npos;
    if (erase == 0)
        return ok;
    char *const base = o->ptr;
    const uint32_t tail = o->len - erase - pos;
    crt_memmove(base + pos, base + pos + erase, tail);
    const uint32_t newLen = o->len - erase;
    if (!MSVCP60_Grow(o, newLen, false))
        return ok;
    msvcp_string_eos(o, newLen);
    return ok;
}

/* slot 9 (thiscall, two arguments; ret 8): the parsing without a this */
bool CRandomMaps::ParseMapName(const char *s, msvc6::MsvcString *out)
{
    return ParseMapNameText(s, out);
}

/* 0x4F2B60 (thiscall, two arguments: out, s; ret 8; slot 10). The EH frame of the original only destroys the temporary while
 * unwinding (no catch block), so it is not reproduced; the temporary is released on the normal path, after slot 11.
 * The Settings are copied first, as the original does (0xB8 bytes). */
void CRandomMaps::FormatSettingsName(msvc6::MsvcString *out, const Settings *s)
{
    Settings copy;
    __builtin_memcpy(&copy, s, sizeof(Settings));

    msvc6::MsvcString code;
    code.allocator = 0;
    code.ptr = nullptr;
    code.len = 0;
    code.res = 0;
    /* slot 6 (FormatSettings) of this, then slot 11 (WrapInBrackets) with (out, code) */
    FormatSettings(&copy, &code);
    WrapInBrackets(out, &code);
    code.ReleaseShared();
}

/* 0x4F2970 (stdcall, two arguments: out, name; ret 8; slot 11; the this pointer is not read). Builds a = ">", b = "<",
 * c = b + *name, d = c + a and assigns d to out. The temporaries are released in the order d, c, b, a, with the inline release
 * of the original (ReleaseShared). The EH frame is not reproduced (no catch block). */
void CRandomMaps::WrapInBracketsText(msvc6::MsvcString *out, const msvc6::MsvcString *name)
{
    msvc6::MsvcString a;
    InitFromText(&a, ">");
    msvc6::MsvcString b;
    InitFromText(&b, "<");
    msvc6::MsvcString c;
    S4R_OperatorPlus(&c, &b, name);
    msvc6::MsvcString d;
    S4R_OperatorPlus(&d, &c, &a);
    MSVCP60_AssignStr(out, &d, 0, MSVCP60_npos);
    d.ReleaseShared();
    c.ReleaseShared();
    b.ReleaseShared();
    a.ReleaseShared();
}

/* slot 11 (thiscall, two arguments; ret 8): the wrapping without a this */
void CRandomMaps::WrapInBrackets(msvc6::MsvcString *out, const msvc6::MsvcString *name)
{
    WrapInBracketsText(out, name);
}

/* 0x4F26F0 (stdcall, two arguments: out, name; ret 8; slot 12; the this pointer is not read). A null or empty name becomes
 * "random map". Then x1 = ">", x2 = name, x3 = "<", y1 = x3 + x2, y2 = y1 + x1 and out is assigned y2. y2 is released with
 * _Tidy(true) (the MSVCP60 destructor), the others with the inline release, in the order y1, x3, x2, x1. The EH frame is not
 * reproduced (no catch block). */
void CRandomMaps::WrapNameInBracketsText(msvc6::MsvcString *out, const char *name)
{
    const char *text = name;
    if (text == nullptr || *text == 0)
        text = "random map";
    msvc6::MsvcString x1;
    InitFromText(&x1, ">");
    msvc6::MsvcString x2;
    InitFromText(&x2, text);
    msvc6::MsvcString x3;
    InitFromText(&x3, "<");
    msvc6::MsvcString y1;
    S4R_OperatorPlus(&y1, &x3, &x2);
    msvc6::MsvcString y2;
    S4R_OperatorPlus(&y2, &y1, &x1);
    MSVCP60_AssignStr(out, &y2, 0, MSVCP60_npos);
    y2.Free();
    y1.ReleaseShared();
    x3.ReleaseShared();
    x2.ReleaseShared();
    x1.ReleaseShared();
}

/* slot 12 (thiscall, two arguments; ret 8): the wrapping without a this */
void CRandomMaps::WrapNameInBrackets(msvc6::MsvcString *out, const char *name)
{
    WrapNameInBracketsText(out, name);
}

/* 0x4F2C20 (thiscall, one argument: s; ret 4; slot 13). See the header for the logic. The temporaries of the original are released
 * in the order t6, t2, t1 with the inline release (ReleaseShared); the ones that are released with _Tidy(true) (t4, t3, t5, ext, y)
 * are released where the original does it. The EH frame is not reproduced (no catch block). The result is void: the original leaves
 * whatever the last release put in eax, and no caller in the rebuilt code reads it. */
void CRandomMaps::ResolveMapName(msvc6::MsvcString *s)
{
    msvc6::MsvcString t1;
    t1.InitEmpty();
    MSVCP60_AssignStr(&t1, s, 0, MSVCP60_npos);

    msvc6::MsvcString t2;
    t2.InitEmpty();
    t2.Assign("");

    if (s->len > 4) {
        const uint32_t tail = s->len - 4;
        msvc6::MsvcString t3;
        t3.InitEmpty();
        t3.Assign(".exe");
        msvc6::MsvcString t4;
        msvcp_string_substr(s, &t4, tail, 4);
        const bool isExe = MSVCP60_EqStr(&t4, &t3);
        t4.Free();
        t3.Free();
        if (isExe) {
            msvc6::MsvcString t5;
            msvcp_string_substr(s, &t5, 0, tail);
            MSVCP60_AssignStr(&t1, &t5, 0, MSVCP60_npos);
            t5.Free();
            msvc6::MsvcString ext;
            InitFromText(&ext, ".exe");
            MSVCP60_AssignStr(&t2, &ext, 0, MSVCP60_npos);
            ext.Free();
        }
    }

    msvc6::MsvcString t6;
    t6.InitEmpty();
    /* slot 8 (Slot8) of this with (t1, t6); the original tests only al */
    const uint32_t r = Slot8(&t1, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&t6)));
    if ((r & 0xFF) != 0) {
        msvc6::MsvcString y;
        S4R_OperatorPlus(&y, &t6, &t2);
        MSVCP60_AssignStr(s, &y, 0, MSVCP60_npos);
        y.Free();
    }
    t6.ReleaseShared();
    t2.ReleaseShared();
    t1.ReleaseShared();
}

/* ---- the hook entries: each one calls the member of the same name, qualified (the class is final, and a call through
   the thunk must not reach the hook again) ---- */

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword10(CRandomMaps *self)
{
    const uint32_t result = self->CRandomMaps::ReturnDword10();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword0CIfFlag04(CRandomMaps *self)
{
    const uint32_t result = self->CRandomMaps::ReturnDword0CIfFlag04();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword08Plus0xC4IfFlag04(CRandomMaps *self)
{
    const uint32_t result = self->CRandomMaps::ReturnDword08Plus0xC4IfFlag04();
    S4R_NO_TAIL_JUMP();
    return result;
}

CRandomMaps *CC_THISCALL S4R_CRandomMaps_ScalarDeletingDtor(CRandomMaps *self, uint32_t flags)
{
    CRandomMaps *const result = self->CRandomMaps::ScalarDeletingDtor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CRandomMaps_Init(CRandomMaps *self, void *params)
{
    self->CRandomMaps::Init(params);
    S4R_NO_TAIL_JUMP();
}

/* 0x4F1D60 (thiscall, ret 0): the startup thunk constructs the object in place at its fixed address */
void CC_THISCALL S4R_CRandomMaps_InitializeFields(CRandomMaps *self)
{
    new (self) CRandomMaps();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CRandomMaps_ReleaseOwned(CRandomMaps *self)
{
    self->CRandomMaps::ReleaseOwned();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CRandomMaps_RunGenerator(CRandomMaps *self)
{
    const bool result = self->CRandomMaps::RunGenerator();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CRandomMaps_ForwardToSlot5(CRandomMaps *self, void *a, const void *s)
{
    const uint32_t result = self->CRandomMaps::ForwardToSlot5(a, s);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CRandomMaps_Slot8(CRandomMaps *self, const void *s, uint32_t b)
{
    const uint32_t result = self->CRandomMaps::Slot8(s, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the stdcall slots call the bodies without a this (the thunk has no object to forward to) */
bool CC_STDCALL S4R_CRandomMaps_ParseSettings(CRandomMaps::Settings *out, const char *name)
{
    const bool result = CRandomMaps::DecodeSettingsCode(out, name);
    S4R_NO_TAIL_JUMP();
    return result;
}

char *CC_STDCALL S4R_CRandomMaps_EncodeSettings(const CRandomMaps::Settings *s, char *out)
{
    char *const result = CRandomMaps::EncodeSettingsCode(s, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CRandomMaps_FormatSettings(CRandomMaps *self, const CRandomMaps::Settings *s, msvc6::MsvcString *out)
{
    self->CRandomMaps::FormatSettings(s, out);
    S4R_NO_TAIL_JUMP();
}

bool CC_STDCALL S4R_CRandomMaps_ParseMapName(const char *s, msvc6::MsvcString *out)
{
    const bool result = CRandomMaps::ParseMapNameText(s, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CRandomMaps_FormatSettingsName(CRandomMaps *self, msvc6::MsvcString *out, const CRandomMaps::Settings *s)
{
    self->CRandomMaps::FormatSettingsName(out, s);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_CRandomMaps_WrapInBrackets(msvc6::MsvcString *out, const msvc6::MsvcString *name)
{
    CRandomMaps::WrapInBracketsText(out, name);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_CRandomMaps_WrapNameInBrackets(msvc6::MsvcString *out, const char *name)
{
    CRandomMaps::WrapNameInBracketsText(out, name);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CRandomMaps_ResolveMapName(CRandomMaps *self, msvc6::MsvcString *s)
{
    self->CRandomMaps::ResolveMapName(s);
    S4R_NO_TAIL_JUMP();
}
