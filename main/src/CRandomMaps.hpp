/* CRandomMaps.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * CRandomMaps (RTTI CRandomMaps, exe vtable 0x5E8EF8). A C++ class with the exe's 17 slots as virtual methods, in the exe's
 * slot order: 0 (0x4F1E00, Init), 1 (0x4F1DC0, ReleaseOwned), 2 (0x4F1EE0, RunGenerator), 3 (0x4F1DA0), 4 (0x4F2220), 5 (0x4F1F10,
 * parse a settings code), 6 (0x4F2370, format the settings as a code), 7 (0x4F2240, encode the settings), 8 (0x4F26B0),
 * 9 (0x4F2450, parse a name in angle brackets), 10 (0x4F2B60, format a settings name), 11 (0x4F2970), 12 (0x4F26F0),
 * 13 (0x4F2C20, resolve a map name), 14 (0x4F2F30), 15 (0x4F2F40) and 16 (0x4F1D80, scalar deleting destructor).
 * The slots 5, 7, 9, 11 and 12 are stdcall in the exe and do not read this; as virtuals they are thiscall methods that ignore it.
 * Their bodies are the static members with the Text / Code suffix, which the stdcall hook thunks call as well.
 * The game's one object (0x7D2088 in the exe, Instance() here) is constructed in place by the startup thunk. The fields are named after their use;
 * their meaning is not fully known yet (the names are guesses).
 */
#ifndef S4R_CRANDOMMAPS_HPP
#define S4R_CRANDOMMAPS_HPP

#include <stddef.h>
#include "msvc6.h"
#include "msvc6_string.h"
#include "WrapperTrace.hpp"

class CRandomMaps final {
public:
    /* The settings block of the random map (0xB8 bytes, filled by ParseSettings and read by EncodeSettings). The first
     * dword is the size (0xB8). Nine 16-byte entries start at +0x28; each one starts with the dword 0x10 and is otherwise
     * not written by the rebuilt code. */
    struct Settings {
        struct Entry {
            uint32_t head;      /* 0x10 */
            uint8_t  body[12];  /* not written by the rebuilt code */
        };
        uint32_t size;          /* +0x00: 0xB8 */
        uint32_t dword04;       /* +0x04: 0..999999 (a 20-bit field of the code) */
        uint32_t dword08;       /* +0x08: 256..1024 in steps of 64 */
        uint32_t dword0C;       /* +0x0C: 10..90 in steps of 10 */
        uint32_t dword10;       /* +0x10: 5, 10 or 15 */
        uint32_t dword14;       /* +0x14: 0..3 */
        uint32_t reserved18[2]; /* +0x18, +0x1C: not written by ParseSettings */
        uint32_t dword20;       /* +0x20: 1..8 */
        uint32_t reserved24;    /* +0x24: not written by ParseSettings */
        Entry    entries[9];    /* +0x28 */
    };

    /* 0x4F1D60 (thiscall, no arguments; the static initializer, the startup thunk S4R_CRandomMaps_InitializeFields, constructs
     * the object in place): the vtable, isInitialized 0, mapGeneratorHost, previewBuffer and mapFile 0. */
    CRandomMaps();

    /* the game's one object; zero until the startup list constructs it */
    static CRandomMaps *Instance()
    {
        alignas(CRandomMaps) static uint8_t storage[sizeof(CRandomMaps)];
        return reinterpret_cast<CRandomMaps *>(storage);
    }

    /* ---- the virtual slots, in the exe's slot order ---- */

    /* Slot 0 at 0x4F1E00 (thiscall, one argument: params; ret 4): calls ReleaseOwned, sets isInitialized, then creates the host
     * (0x140 bytes, its constructor gets params), the 0xC800 buffer and the 0x47C CMapFile. InitRandomMap(host, params) of
     * MapGenerator.dll runs, then CreatePreview(host, buffer, 0xA0). The EH frame of the original is not reproduced (its handler
     * 0x5B9A96 was not read). */
    virtual void Init(void *params);

    /* Slot 1 at 0x4F1DC0 (thiscall, no arguments; ret 0): clears isInitialized, deletes the host (its ScalarDeletingDtor with flag
     * 1), frees the buffer and releases the CMapFile through its own slot 0 (with flag 1). Each pointer is cleared after its release. */
    virtual void ReleaseOwned();

    /* Slot 2 at 0x4F1EE0 (thiscall, no arguments; ret 0): when isInitialized is set, runs MapGenerator.dll GenerateRandomMap on
     * the host (stdcall), then the host's WriteBlocks with the CMapFile; returns true. Otherwise returns false. */
    virtual bool RunGenerator();

    /* Slot 3 at 0x4F1DA0 (thiscall, no stack argument; ret 0): returns the dword at +0x10 (the CMapFile). */
    virtual uint32_t ReturnDword10();

    /* Slot 4 at 0x4F2220 (thiscall, two arguments: a, then a string-like object s; ret 8): calls slot 5 (ParseSettings) with
     * (a, the char pointer at s+4), or with the empty string when that pointer is 0. Returns the result of that call. */
    virtual uint32_t ForwardToSlot5(void *a, const void *s);

    /* Slot 5 at 0x4F1F10 (thiscall, two arguments: out, name; ret 8; the this pointer is not read): see DecodeSettingsCode. */
    virtual bool ParseSettings(Settings *out, const char *name);

    /* Slot 6 at 0x4F2370 (thiscall, two arguments: s, out; ret 8): calls slot 7 (EncodeSettings) of this for s into a 0x400
     * byte buffer and assigns the 8 characters to the std::string out (the copy-on-write and capacity logic of MSVCP60 is the
     * one of the original). */
    virtual void FormatSettings(const Settings *s, msvc6::MsvcString *out);

    /* Slot 7 at 0x4F2240 (stdcall, two arguments: s, out; ret 8; the this pointer is not read): see EncodeSettingsCode. */
    virtual char *EncodeSettings(const Settings *s, char *out);

    /* Slot 8 at 0x4F26B0 (thiscall, two arguments: s, then b; ret 8): the pointer passed on is 0 when the length at s+8 is 0;
     * otherwise the char pointer at s+4, or the empty string when that pointer is 0. Calls slot 9 (ParseMapName) of this with
     * (that pointer, b) and returns its result. */
    virtual uint32_t Slot8(const void *s, uint32_t b);

    /* Slot 9 at 0x4F2450 (stdcall, two arguments: s, out; ret 8; the this pointer is not read): see ParseMapNameText. */
    virtual bool ParseMapName(const char *s, msvc6::MsvcString *out);

    /* Slot 10 at 0x4F2B60 (thiscall, two arguments: out, s; ret 8): copies the Settings at s, formats them as the 8-character code
     * with slot 6 into a temporary string, then calls slot 11 with (out, the code). The temporary is released after that call. The
     * EH frame of the original is not reproduced (no catch block). */
    virtual void FormatSettingsName(msvc6::MsvcString *out, const Settings *s);

    /* Slot 11 at 0x4F2970 (stdcall, two arguments: out, name; ret 8; the this pointer is not read): see WrapInBracketsText. */
    virtual void WrapInBrackets(msvc6::MsvcString *out, const msvc6::MsvcString *name);

    /* Slot 12 at 0x4F26F0 (stdcall, two arguments: out, name; ret 8; the this pointer is not read): see WrapNameInBracketsText. */
    virtual void WrapNameInBrackets(msvc6::MsvcString *out, const char *name);

    /* Slot 13 at 0x4F2C20 (thiscall, one argument: s, a string-like object; ret 4): the copy t1 of s is taken. When s is longer
     * than 4 characters and its last 4 characters are ".exe", t1 becomes s without those 4 characters and the suffix t2 becomes
     * ".exe" (otherwise t2 is ""). Slot 8 then parses t1 into a temporary t6; when that returns true, s is assigned t6 + t2. s
     * is changed in place. */
    virtual void ResolveMapName(msvc6::MsvcString *s);

    /* Slot 14 at 0x4F2F30 (thiscall, no arguments; ret 0): returns the dword at +0x0C when isInitialized is set, otherwise 0. */
    virtual uint32_t ReturnDword0CIfFlag04();

    /* Slot 15 at 0x4F2F40 (thiscall, no arguments; ret 0): returns the dword at +0x08 plus 0xC4 (an offset into the object that
     * +0x08 points to) when isInitialized is set and the dword at +0x08 is not 0; otherwise 0. */
    virtual uint32_t ReturnDword08Plus0xC4IfFlag04();

    /* Slot 16 at 0x4F1D80 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor. Runs ReleaseOwned(), then
     * deletes the object (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    virtual CRandomMaps *ScalarDeletingDtor(uint32_t flags);

    /* 0x4F1DB0 (thiscall, no arguments; ret 0): the exe stores its vtable and jumps to ReleaseOwned; the object has its own vptr. */
    void SetVtableAndReleaseOwned();

    /* ---- the bodies of the stdcall slots (no this): the hook thunks and the virtuals above call them ---- */

    /* Body of slot 5 (0x4F1F10): decodes the 8-character code in name (case-insensitive, base 32: '0'-'9' then 'A'-'V', the
     * eighth character must be '0') into out. Returns false, with out all zero, when the code is not valid. */
    __attribute__((noinline)) static bool DecodeSettingsCode(Settings *out, const char *name);

    /* Body of slot 7 (0x4F2240): writes the 8-character code of s to out (and a NUL at out[8]). A null s gives an empty out, a
     * null out is left alone. Returns out in every case (the original leaves it in eax). */
    __attribute__((noinline)) static char *EncodeSettingsCode(const Settings *s, char *out);

    /* Body of slot 9 (0x4F2450): when s is at least two characters long and is wrapped in '<' and '>', out takes the text between
     * them and the result is true. Otherwise out is assigned "random map" and the result is false. out may be null. */
    __attribute__((noinline)) static bool ParseMapNameText(const char *s, msvc6::MsvcString *out);

    /* Body of slot 11 (0x4F2970): out = "<" + name + ">". The temporaries are released in the order d, c, b, a. */
    static void WrapInBracketsText(msvc6::MsvcString *out, const msvc6::MsvcString *name);

    /* Body of slot 12 (0x4F26F0): out = "<" + name + ">", where a null or empty name becomes "random map". */
    static void WrapNameInBracketsText(msvc6::MsvcString *out, const char *name);

    /* ---- the callers' wrappers: each one counts the call (WrapperTrace.hpp) and calls the virtual slot of the same number ---- */
    void CallInit(void *params)
    {
        S4R_COUNT_WRAPPER(CRandomMaps_Init);
        Init(params);
    }
    void CallReleaseOwned()
    {
        S4R_COUNT_WRAPPER(CRandomMaps_ReleaseOwned);
        ReleaseOwned();
    }
    bool CallRunGenerator()
    {
        S4R_COUNT_WRAPPER(CRandomMaps_RunGenerator);
        return RunGenerator();
    }
    uint32_t CallReturnDword10()
    {
        S4R_COUNT_WRAPPER(CRandomMaps_ReturnDword10);
        return ReturnDword10();
    }
    uint8_t CallForwardToSlot5(void *a, const void *s)
    {
        S4R_COUNT_WRAPPER(CRandomMaps_ForwardToSlot5);
        return static_cast<uint8_t>(ForwardToSlot5(a, s));
    }
    bool CallParseSettings(Settings *out, const char *name)
    {
        S4R_COUNT_WRAPPER(CRandomMaps_ParseSettings);
        return ParseSettings(out, name);
    }
    void CallEncodeSettings(const Settings *s, char *out)
    {
        S4R_COUNT_WRAPPER(CRandomMaps_EncodeSettings);
        EncodeSettings(s, out);
    }
    uint8_t CallSlot8(const void *s, uint32_t b)
    {
        S4R_COUNT_WRAPPER(CRandomMaps_Slot8);
        return static_cast<uint8_t>(Slot8(s, b));
    }
    bool CallParseMapName(const char *s, msvc6::MsvcString *out)
    {
        S4R_COUNT_WRAPPER(CRandomMaps_ParseMapName);
        return ParseMapName(s, out);
    }
    void CallFormatSettingsName(msvc6::MsvcString *out, const Settings *s)
    {
        S4R_COUNT_WRAPPER(CRandomMaps_FormatSettingsName);
        FormatSettingsName(out, s);
    }
    void CallResolveMapName(msvc6::MsvcString *s)
    {
        S4R_COUNT_WRAPPER(CRandomMaps_ResolveMapName);
        ResolveMapName(s);
    }
    uint32_t CallReturnDword0CIfFlag04()
    {
        S4R_COUNT_WRAPPER(CRandomMaps_ReturnDword0CIfFlag04);
        return ReturnDword0CIfFlag04();
    }
    uint32_t CallReturnDword08Plus0xC4IfFlag04()
    {
        S4R_COUNT_WRAPPER(CRandomMaps_ReturnDword08Plus0xC4IfFlag04);
        return ReturnDword08Plus0xC4IfFlag04();
    }

    /* ---- the fields of the object (the vptr of the class is the dword at +0x00) ---- */
    /* +0x04: set by Init (after ReleaseOwned, before the host is made), cleared by ReleaseOwned and the constructor. RunGenerator
       and the getters at slots 14 and 15 return nothing while it is 0, so it reads as "this object holds a generated map". */
    uint8_t  isInitialized;
    /* +0x08: the CMapGeneratorHost made by Init (0 = none); its address is passed to MapGenerator.dll (InitRandomMap, GenerateRandomMap) */
    uint32_t mapGeneratorHost;
    /* +0x0C: the 0xC800-byte preview buffer made by Init; CreatePreview fills it and slot 14 returns its address */
    uint32_t previewBuffer;
    /* +0x10: the CMapFile made by Init (0x47C bytes, closed flag set); RunGenerator and slot 3 hand it on, ReleaseOwned destroys it */
    uint32_t mapFile;
};

static_assert(sizeof(CRandomMaps) == 0x14, "CRandomMaps is 0x14 bytes (the vptr and four fields)");
static_assert(offsetof(CRandomMaps, isInitialized) == 0x04, "isInitialized");
static_assert(offsetof(CRandomMaps, mapGeneratorHost) == 0x08, "mapGeneratorHost");
static_assert(offsetof(CRandomMaps, previewBuffer) == 0x0C, "previewBuffer");
static_assert(offsetof(CRandomMaps, mapFile) == 0x10, "mapFile");

static_assert(sizeof(CRandomMaps::Settings) == 0xB8, "Settings is 0xB8 bytes");
static_assert(offsetof(CRandomMaps::Settings, size) == 0x00, "Settings::size");
static_assert(offsetof(CRandomMaps::Settings, dword04) == 0x04, "Settings::dword04");
static_assert(offsetof(CRandomMaps::Settings, dword08) == 0x08, "Settings::dword08");
static_assert(offsetof(CRandomMaps::Settings, dword0C) == 0x0C, "Settings::dword0C");
static_assert(offsetof(CRandomMaps::Settings, dword10) == 0x10, "Settings::dword10");
static_assert(offsetof(CRandomMaps::Settings, dword14) == 0x14, "Settings::dword14");
static_assert(offsetof(CRandomMaps::Settings, dword20) == 0x20, "Settings::dword20");
static_assert(offsetof(CRandomMaps::Settings, entries) == 0x28, "Settings::entries");

/* the hook entries (thiscall, except the stdcall ones of the slots that have no this pointer, which have ret 8) */
bool CC_STDCALL S4R_CRandomMaps_ParseSettings(CRandomMaps::Settings *out, const char *name); /* 0x4F1F10 (ret 8) */
char *CC_STDCALL S4R_CRandomMaps_EncodeSettings(const CRandomMaps::Settings *s, char *out); /* 0x4F2240 (ret 8) */
void CC_THISCALL S4R_CRandomMaps_FormatSettings(CRandomMaps *self, const CRandomMaps::Settings *s, msvc6::MsvcString *out); /* 0x4F2370 (ret 8) */
bool CC_STDCALL S4R_CRandomMaps_ParseMapName(const char *s, msvc6::MsvcString *out); /* 0x4F2450 (ret 8) */
CRandomMaps *CC_THISCALL S4R_CRandomMaps_ScalarDeletingDtor(CRandomMaps *self, uint32_t flags); /* 0x4F1D80 */
void CC_THISCALL S4R_CRandomMaps_Init(CRandomMaps *self, void *params); /* 0x4F1E00 (ret 4) */
void CC_THISCALL S4R_CRandomMaps_ReleaseOwned(CRandomMaps *self); /* 0x4F1DC0 */
void CC_THISCALL S4R_CRandomMaps_SetVtableAndReleaseOwned(CRandomMaps *self); /* 0x4F1DB0 (ret 0) */
void CC_THISCALL S4R_CRandomMaps_InitializeFields(CRandomMaps *self); /* 0x4F1D60 (ret 0): the constructor in place */
bool CC_THISCALL S4R_CRandomMaps_RunGenerator(CRandomMaps *self); /* 0x4F1EE0 */
uint32_t CC_THISCALL S4R_CRandomMaps_ForwardToSlot5(CRandomMaps *self, void *a, const void *s); /* 0x4F2220 */
uint32_t CC_THISCALL S4R_CRandomMaps_Slot8(CRandomMaps *self, const void *s, uint32_t b); /* 0x4F26B0 */
uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword10(CRandomMaps *self); /* 0x4F1DA0 */
uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword0CIfFlag04(CRandomMaps *self); /* 0x4F2F30 */
uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword08Plus0xC4IfFlag04(CRandomMaps *self); /* 0x4F2F40 */
void CC_THISCALL S4R_CRandomMaps_FormatSettingsName(CRandomMaps *self, msvc6::MsvcString *out, const CRandomMaps::Settings *s); /* 0x4F2B60 (ret 8) */
void CC_STDCALL S4R_CRandomMaps_WrapInBrackets(msvc6::MsvcString *out, const msvc6::MsvcString *name); /* 0x4F2970 (ret 8) */
void CC_STDCALL S4R_CRandomMaps_WrapNameInBrackets(msvc6::MsvcString *out, const char *name); /* 0x4F26F0 (ret 8) */
void CC_THISCALL S4R_CRandomMaps_ResolveMapName(CRandomMaps *self, msvc6::MsvcString *s); /* 0x4F2C20 (ret 4) */

#endif
