/* config/CConfigManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CCONFIGMANAGER_HPP
#define S4R_CCONFIGMANAGER_HPP

#include "config/ConfigVariables.hpp"
#include "msvc6_string.h"
#include "msvc6.h"
#include "msvc6/StringMap.hpp"
#include "msvc6_list.h"
#include "config/ConfigSection.hpp"
#include "config/ConfigTableEntry.hpp"
#include "engine/ScreenMode.hpp"
#include "engine/GraphicsFlags.hpp"
#include "WrapperTrace.hpp"

namespace config {
class CConfigManager;
class CConfigVar;
}
/* hook entries declared before the class: the inline wrappers below call them (their definitions are in CConfigManagerValues.cpp
   and CConfigManager_Register.cpp) */
int32_t CC_THISCALL S4R_CConfigManager_GetInt(config::CConfigManager *self, const char *sec, const char *key, int32_t def); /* 0x598270 */
msvc6::MsvcString *CC_THISCALL S4R_CConfigManager_GetString(config::CConfigManager *self, msvc6::MsvcString *out, const char *sec, const char *key, const msvc6::MsvcString *def); /* 0x598950 */
void CC_THISCALL S4R_CConfigManager_RegisterTable(config::CConfigManager *self, const config::ConfigTableEntry *table, int32_t count); /* 0x598020 */
void CC_THISCALL S4R_CConfigManager_Register(config::CConfigManager *self, const char *sec, const char *key, config::CConfigVar *variable); /* 0x5990C0 */
bool CC_THISCALL S4R_CConfigManager_Save(config::CConfigManager *self, const char *sec, const char *path); /* 0x598D60 */

/* BaseLib configuration manager (singleton behind GetConfig 0x5994E0, vtable 0x604EF0) */
namespace config {

class CConfigVar;
struct CEncodedTextFile;

class CConfigManager {
public:
    /* a node of the `sections` map and of a section's key map: the value is returned by 0x597EF0 */
    using ValueNode = msvc6::StringMapNode;

    /* 0x597EF0 (virtual slot 8; thiscall, one stack argument: the name; ret 4): the value the map holds for the name, -1 when
       the name is null or empty or the map has no such key. The method's name is a guess */
    int32_t LookupValue(const char *name);

    /* layout of the 0x20-byte object built by S4R_GetConfig (CConfigManager.cpp) */
    const void              *vtable;   /* +0x00: VTBL_ConfigManagerBase while it is built, VTBL_ConfigManager after */
    msvc6::NameMap::Map sections; /* +0x04: the std::map of sections and keys (0x10 bytes; head +0x08, multi +0x0C, size +0x10) */
    msvc6::List<uint32_t>   list;     /* +0x14: std::list (alloc +0x14, head +0x18, size +0x1C); the element type is not known */

    /* g_pConfig (0xA32A34): the pointer variable the game reads its configuration through (reference: assigned at start-up) */
    static CConfigManager * &Current() { static CConfigManager *value{}; return value; } /* 0xA32A34 */
    /* g_pConfigManager (0xA32B6C): the singleton behind GetConfig (0x5994E0), created on first use */
    static CConfigManager *&Manager() { static CConfigManager *manager; return manager; } /* 0xA32B6C */
    /* the vtables of the manager: the base part while it is built (0x604EAC), the class after (0x604EF0) */
    static const void *BaseVtable() { return reinterpret_cast<const void *>(0x00604EACu); }
    static const void *Vtable() { return reinterpret_cast<const void *>(0x00604EF0u); }
    /* GAMESETTINGS values: the config variables (globals at 0x7B8xxx), read and written by ReadSettings and the option screens */
    static int &Language() { return ::config::ConfigVariables::Value(::config::ConfigVariable::MISCDATA1_Language); } /* 1 = German */
    static int &WindowHeight() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_WindowHeight); }
    static int &Fullscreen() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_Fullscreen); } /* "gfxfullscreen" */
    static int &WindowWidth() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_WindowWidth); }
    static int &PlayIntro() { return ::config::ConfigVariables::Value(::config::ConfigVariable::ADVGAMESETTINGS_ShowVideos); } /* ShowVideos */
    /* the graphics options of GameSettings.cfg and Video.cfg as flags. Object hardware without landscape hardware
       reads as off */
    static GraphicsFlags Graphics()
    {
        GraphicsFlags flags = GraphicsFlags::None;
        flags = WithGraphicsFlag(flags, GraphicsFlags::LandscapeHardware, StoredLandscapeHardware() == 1);
        if (StoredLandscapeHardware() == 1 && StoredObjectHardware() == 1)
            flags = flags | GraphicsFlags::LandscapeAndObjectHardware;
        flags = WithGraphicsFlag(flags, GraphicsFlags::HighTextureQuality, StoredTextureQuality() != 0);
        flags = WithGraphicsFlag(flags, GraphicsFlags::TextureFiltering, StoredFiltering() == 1);
        flags = WithGraphicsFlag(flags, GraphicsFlags::PureSoftware, StoredPureSoftwareMode() != 0);
        return WithGraphicsFlag(flags, GraphicsFlags::ForceBlit, StoredForceBlit() != 0);
    }
    /* stores the four options of GameSettings.cfg (saving the file is the caller's); the Video.cfg ones are only read */
    static void SetGraphics(GraphicsFlags flags)
    {
        StoredLandscapeHardware() = HasGraphicsFlag(flags, GraphicsFlags::LandscapeHardware);
        StoredObjectHardware() = HasGraphicsFlag(flags, GraphicsFlags::LandscapeAndObjectHardware);
        StoredTextureQuality() = HasGraphicsFlag(flags, GraphicsFlags::HighTextureQuality);
        StoredFiltering() = HasGraphicsFlag(flags, GraphicsFlags::TextureFiltering);
    }
    static int &MusicOn() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_MusicEnabled); }
    static int &MusicVolume() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_MusicVolume); }
    static int &Sound2On() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_SoundFXEnabled); }
    static int &Sound2Volume() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_SoundFXVolume); }
    static ::engine::ScreenMode::Id &GfxMode() { return reinterpret_cast<::engine::ScreenMode::Id &>(::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_Screenmode)); } /* Screenmode */
    static int &BorderScroll() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_BorderScroll); }
    static int &ScrollStep() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_ScrollStepValue); }
    static int &MsgHistory() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_MsgHistory); }
    static int &MsgLevelMask() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_MsgLevelMask); }
    static int &VoiceChatEnabled() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_VoiceChatEnabled); }
    static int &VoiceChatVolume() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_VoiceChatVolume); }
    static int &VoiceChatMicro() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_VoiceChatMicro); }
    static int &MP3UserFolder() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_MP3UserFolder); }
    static int &ExtendedTooltip() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_ExtendedTooltip); }
    static int &PopupAllMsgs() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_PopupAllMsgs); }
    /* 0x4BDAE0 (cdecl, one argument: the result; ret 0; returns the result): a copy of the player name (PlayerNameW(), set by S4R_SetPlayerName) as a std::wstring: the allocator byte, then assign(name, 0, npos) */
    static msvc6::MsvcWString *CC_CDECL CopyPlayerName(msvc6::MsvcWString *out);
    /* the player's name (wide), set by S4R_SetPlayerName (CConfigManager.cpp) */
    static msvc6::MsvcWString *PlayerNameW() { alignas(4) static uint8_t storage[sizeof(msvc6::MsvcWString)]{}; return reinterpret_cast<msvc6::MsvcWString *>(storage); } /* 0x7B8D00 */
    /* [9]: "(AI) " + AINAMES.Player1..9 (16-byte entries); AiNamesEnd() is the end of the table */
    static msvc6::MsvcWString *AiNames() { alignas(4) static uint8_t storage[9 * sizeof(msvc6::MsvcWString)]{}; return reinterpret_cast<msvc6::MsvcWString *>(storage); } /* 0x7B8BA8 */
    static msvc6::MsvcWString *AiNamesEnd() { return AiNames() + 9; }
    /* the URLs read from Web.cfg and MISCDATA1 (ReadUrl in CConfigManager.cpp); HelpUrl* and NormUrl* are
       also the lobby's TextA..TextD (game/states/lobby/CStateLobbyMultiplayerType.hpp) */
    static msvc6::MsvcString *HelpUrlEnglish() { alignas(4) static uint8_t storage[sizeof(msvc6::MsvcString)]{}; return reinterpret_cast<msvc6::MsvcString *>(storage); } /* 0x7B8C38 */
    static msvc6::MsvcString *NormUrlEnglish() { alignas(4) static uint8_t storage[sizeof(msvc6::MsvcString)]{}; return reinterpret_cast<msvc6::MsvcString *>(storage); } /* 0x7B8B88 */
    static msvc6::MsvcString *HelpUrlGerman() { alignas(4) static uint8_t storage[sizeof(msvc6::MsvcString)]{}; return reinterpret_cast<msvc6::MsvcString *>(storage); } /* 0x7B8C98 */
    static msvc6::MsvcString *NormUrlGerman() { alignas(4) static uint8_t storage[sizeof(msvc6::MsvcString)]{}; return reinterpret_cast<msvc6::MsvcString *>(storage); } /* 0x7B8CF0 */
    static msvc6::MsvcString *ManualUrl() { alignas(4) static uint8_t storage[sizeof(msvc6::MsvcString)]{}; return reinterpret_cast<msvc6::MsvcString *>(storage); } /* 0x7B8E10 */
    static msvc6::MsvcString *TipsUrl() { alignas(4) static uint8_t storage[sizeof(msvc6::MsvcString)]{}; return reinterpret_cast<msvc6::MsvcString *>(storage); } /* 0x7B8E50 */
    /* 0x4EBF10 (cdecl, no arguments; plain ret): stores 0 in Fullscreen and MusicEnabled (GAMESETTINGS) and in ShowVideos
       (ADVGAMESETTINGS), through the entries of Current() (virtual slot 8 of each entry). The callers are not known; the name
       says what it stores (CConfigManager_ZeroFullscreenMusicAndVideos.cpp) */
    static void CC_CDECL ZeroFullscreenMusicAndVideoSettings();
private:
    /* the config variables behind Graphics() */
    static int &StoredTextureQuality() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_TextureQuality); }
    static int &StoredLandscapeHardware() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_LandscapeHardware); }
    static int &StoredObjectHardware() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_ObjectHardware); }
    static int &StoredPureSoftwareMode() { return ::config::ConfigVariables::Value(::config::ConfigVariable::ADVGAMESETTINGS_PureSoftwareMode); }
    static int &StoredForceBlit() { return ::config::ConfigVariables::Value(::config::ConfigVariable::ADVGAMESETTINGS_ForceBlit); }
    static int &StoredFiltering() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_Filtering); }

public:
    void SetCommandLine(const char *sec, unsigned argc, char **argv)
    {
        /* direct: virtual slot 2 of 0x604EF0 has the single body 0x5963E0 = ParseCommandLineSection; the result is not read */
        ParseCommandLineSection(sec, static_cast<int32_t>(argc), argv);
    }
    int GetInt(const char *sec, const char *key, int def)
    {
        S4R_COUNT_WRAPPER(CConfigManager_GetInt);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_GetInt))
            return ((int (CC_THISCALL *)(CConfigManager *, const char *, const char *, int))VFUNC(this, 3))(this, sec, key, def);
        return S4R_CConfigManager_GetInt(this, sec, key, def);
    }
    /* returns std::string: hidden out pointer first */
    msvc6::MsvcString *GetString(msvc6::MsvcString *ret, const char *sec, const char *key, const msvc6::MsvcString *def)
    {
        S4R_COUNT_WRAPPER(CConfigManager_GetString);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_GetString))
            return ((msvc6::MsvcString * (CC_THISCALL *)(CConfigManager *, msvc6::MsvcString *, const char *, const char *, const msvc6::MsvcString *))
                        VFUNC(this, 5))(this, ret, sec, key, def);
        return S4R_CConfigManager_GetString(this, ret, sec, key, def);
    }
    /* number of keys of a section (the playlist loader, CSoundManager.cpp, takes it as the number of entries) */
    int GetKeyCount(const char *sec)
    {
        S4R_COUNT_WRAPPER(CConfigManager_GetKeyCount);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_GetKeyCount))
            return ((int (CC_THISCALL *)(CConfigManager *, const char *))VFUNC(this, 10))(this, sec);
        return SectionKeyCount(sec);
    }
    /* 0x596780 (thiscall, one stack argument: the path; virtual slot 1 of VTBL_ConfigManager 0x604EF0; returns eax): calls
       slot 16 with (path, 0) and returns what that call returns. The name is a guess. */
    uint32_t Slot1(const char *path);
    /* 0x599CB0 (thiscall, one stack argument: the flags; ret 4; returns this): the scalar deleting destructor of VTBL_ConfigManagerBase
       (0x604EAC): stores that vtable, then game_delete when bit 0 of the flags is set */
    CConfigManager *ScalarDeleting(uint8_t flags);
    /* 0x5963C0 (virtual slot 0 of VTBL_ConfigManager 0x604EF0; thiscall, one stack argument: the flags; ret 4; returns this): the
       scalar deleting destructor: the body 0x596270 (thiscall, no arguments, ret 0; stores VTBL_ConfigManager, then destroys the
       list and the map; called by address), then game_delete when bit 0 of the flags is set */
    CConfigManager *DeletingDtor(uint8_t flags);
    /* 0x599CA0 (thiscall, no arguments; ret 0): the base-part store, stores VTBL_ConfigManagerBase (0x604EAC) and nothing else */
    void SetVtableOnly();
    /* 0x596270 (thiscall, no arguments; plain ret): the body of the destructor: the sections and the list, the sections map, the shared
     * nil of the map and the vtable (CConfigManager_Destruct.cpp) */
    void DestructBody();
    void *GetEntry(const char *sec, const char *key)
    {
        S4R_COUNT_WRAPPER(CConfigManager_GetEntry);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_GetEntry))
            return ((void *(CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 6))(this, sec, key);
        return FindVar(sec, key);
    }
    void RegisterTable(const void *table, int count)
    {
        S4R_COUNT_WRAPPER(CConfigManager_RegisterTable);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_RegisterTable))
            ((void (CC_THISCALL *)(CConfigManager *, const void *, int))VFUNC(this, 7))(this, table, count);
        else
            S4R_CConfigManager_RegisterTable(this, static_cast<const config::ConfigTableEntry *>(table), count);
    }
    /* virtual slot 9 (0x598D60): returns the result of ConfigSection::Write, false when there is no section (bool in al) */
    bool Save(const char *sec, const char *path)
    {
        S4R_COUNT_WRAPPER(CConfigManager_Save);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_Save))
            return ((bool (CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 9))(this, sec, path);
        return S4R_CConfigManager_Save(this, sec, path);
    }
    void Register(const char *sec, const char *key, void *var)
    {
        S4R_COUNT_WRAPPER(CConfigManager_Register);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_Register))
            ((void (CC_THISCALL *)(CConfigManager *, const char *, const char *, void *))VFUNC(this, 12))(this, sec, key, var);
        else
            S4R_CConfigManager_Register(this, sec, key, static_cast<config::CConfigVar *>(var));
    }
    bool LoadFile(const char *path, const char *sec)
    {
        S4R_COUNT_WRAPPER(CConfigManager_LoadFile);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_LoadFile))
            return ((bool (CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 16))(this, path, sec);
        return LoadFileImpl(path, sec);
    }
    /* the virtual-slot routes of the three calls below are the ones of the members they name (LookupValue 0x597EF0, GetIntIfPresent 0x598470, HasKey 0x598F30) */
    int32_t CallLookupValue(const char *name)
    {
        S4R_COUNT_WRAPPER(CConfigManager_LookupValue);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_LookupValue))
            return ((int32_t (CC_THISCALL *)(CConfigManager *, const char *))VFUNC(this, 8))(this, name);
        return LookupValue(name);
    }
    int32_t CallGetIntIfPresent(const char *sec, const char *key, int32_t defaultValue)
    {
        S4R_COUNT_WRAPPER(CConfigManager_GetIntIfPresent);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_GetIntIfPresent))
            return ((int32_t (CC_THISCALL *)(CConfigManager *, const char *, const char *, int32_t))VFUNC(this, 13))(this, sec, key, defaultValue);
        return GetIntIfPresent(sec, key, defaultValue);
    }
    bool CallHasKey(const char *sec, const char *key)
    {
        S4R_COUNT_WRAPPER(CConfigManager_HasKey);
        if (S4R_WRAPPER_VIRTUAL(CConfigManager_HasKey))
            return ((bool (CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 11))(this, sec, key);
        return HasKey(sec, key);
    }
    /* the body of virtual slot 16 (0x5966F0; the hook S4R_CConfigManager_LoadFile): builds the 0x18-byte string temporary of the
       original frame (ctor 0x5A2D50 from the path), calls LoadFileSections (0x596A70, the core of the load) inside a catch(...)
       that returns false, then destroys the temporary (0x5A2FC0) */
    bool LoadFileImpl(const char *path, const char *section);
    /* 0x597B80 (thiscall, four stack arguments: the text (const std::string &), the values, the count and the maximum (int pointers);
       ret 0x10; no result): reads the comma-separated elements of the text into values, counting them in *count (CConfigManager_ParseIntList.cpp) */
    void ParseIntList(const msvc6::MsvcString *text, int32_t *values, int32_t *count, const int32_t *maximum);
    /* 0x597600 (static: the original ignores ecx, so stdcall; three stack arguments: the line, the key and the operand (std::string &);
       ret 0xC; returns the kind in eax: 0 no '=', 2 bracketed name, 3 value with '.', 4 quoted value, 1 other):
       splits "name[index] = value" in place (CConfigManager_ParseConfigEntry.cpp) */
    static int32_t CC_STDCALL ParseConfigEntry(msvc6::MsvcString *line, msvc6::MsvcString *key, msvc6::MsvcString *operand);
    /* 0x596E70 (static: the original ignores ecx, so stdcall; four stack arguments: the result (std::string *), the text, the
       position (int *, moved past the line and its CR LF) and the end (int *); ret 0x10; returns the result in eax): reads one line
       of the text, its leading blanks dropped; a line that starts with ';' is "" (CConfigManager_ReadLine.cpp) */
    static msvc6::MsvcString *CC_STDCALL ReadLine(msvc6::MsvcString *result, const char *text, int32_t *position, const int32_t *end);
    /* 0x596C20 (static: stdcall in effect, four stack arguments as ReadLine; ret 0x10; returns the result in eax): the name of the
       next "[name]" header of the text, "" when the text ends first (CConfigManager_ReadSectionName.cpp) */
    static msvc6::MsvcString *CC_STDCALL ReadSectionName(msvc6::MsvcString *result, const char *text, int32_t *position, const int32_t *end);
    /* 0x596900 (thiscall, two stack arguments: the text and its end; ret 8; returns bool in al): every section of the text, the
       "[name]" headers and the lines after them (CConfigManager_ParseSections.cpp); false for a null text */
    bool ParseSections(const char *text, int32_t end);
    /* 0x5963E0 (thiscall, three stack arguments: the section, the argument count (signed) and the arguments; ret 0xC; returns bool
       in al): the command line as the section "[section]" with one argument per line, parsed by ParseSections
       (CConfigManager_ParseCommandLineSection.cpp). The wrapper SetCommandLine calls it through virtual slot 2 */
    bool ParseCommandLineSection(const char *section, int32_t argumentCount, char **arguments);
    /* 0x5970A0 (thiscall, four stack arguments: the section, the text, the position (int *) and the end (int *); ret 0x10): the
       key lines of one section, up to the next header (CConfigManager_ParseSectionLines.cpp) */
    void ParseSectionLines(ConfigSection *section, const char *text, int32_t *position, const int32_t *end);
    /* 0x596A70 (thiscall, two stack arguments: the file and the section (null for all); ret 8; returns bool in al): the core of the
       file load: every section of the file, or only the named one (CConfigManager_LoadFileSections.cpp); called by LoadFileImpl */
    bool LoadFileSections(CEncodedTextFile *file, const char *section);
    /* 0x598180 (thiscall, two stack arguments: the name (const std::string &) and the create flag; ret 8): the section of the name
       in the list (+0x14), or a new one appended to the list when create is set; 0 when there is none (ConfigSectionLookup.cpp) */
    ConfigSection *FindSection(const msvc6::MsvcString *name, bool create);
    /* 0x598E50 (virtual slot 10; thiscall, one stack argument: the section name; ret 4): the key count of the section, 0 if none */
    int32_t SectionKeyCount(const char *sec);
    /* 0x598270 (virtual slot 3 of VTBL_ConfigManager 0x604EF0; thiscall, three stack arguments: the section, the key and the default;
       ret 0xC; returns int): the key's value, or the default, which is inserted into the section when the key is missing (CConfigManagerValues.cpp) */
    int32_t GetIntValue(const char *sec, const char *key, int32_t def);
    /* 0x5985E0 (virtual slot 4; the float twin of GetIntValue: thiscall, ret 0xC; returns float on the x87 stack) */
    float GetFloatValue(const char *sec, const char *key, float def);
    /* 0x598950 (virtual slot 5; thiscall: the hidden result string, the section, the key and the default string; ret 0x10; returns the result) */
    msvc6::MsvcString *GetStringValue(msvc6::MsvcString *out, const char *sec, const char *key, const msvc6::MsvcString *def);
    /* 0x598F30 (virtual slot 11; thiscall, two stack arguments: the section and the key; ret 8; bool in al): true when the section
       (created when missing) has the key with an element that is not null; a null section gives false, a null key true (CConfigManagerValues.cpp) */
    bool HasKey(const char *sec, const char *key);
    /* 0x596790 (virtual slot 6; thiscall, two stack arguments: the section and the key; ret 8; returns the element): the key's
       element, or null when the section or the key is missing (CConfigManagerValues.cpp) */
    CConfigVar *FindVar(const char *sec, const char *key);

    /* the body of virtual slot 7 (0x598020; RegisterTable): for each row {value, name}, the name is inserted into the sections map
     * and the node's value is set to the row's value, also when the key existed (CConfigManager_Register.cpp) */
    void RegisterTableEntries(const config::ConfigTableEntry *table, int32_t count);
    /* the body of virtual slot 12 (0x5990C0; Register): the section is found or created, and the key's variable is set when the key has none
     * (ConfigSection::SetVariableIfMissing; CConfigManager_Register.cpp) */
    void RegisterVariable(const char *sec, const char *key, CConfigVar *variable);
    /* the body of virtual slot 9 (0x598D60; Save): the section is found or created and written to the path (ConfigSection::Write) */
    bool SaveSection(const char *sec, const char *path);
    /* virtual slot 13 (0x598470; thiscall, ret 0xC; returns eax): the key's element as an int (its slot 0), or the third argument (the
     * default, returned as its dword) when the section or the key is missing. Nothing is inserted. */
    int32_t GetIntIfPresent(const char *sec, const char *key, int32_t defaultValue);
    /* virtual slot 14 (0x5987E0; thiscall, ret 0xC; float on the x87 stack): the element as a float (its slot 1), or the default (the
     * third argument's dword, loaded as a float) when missing */
    float GetFloatIfPresent(const char *sec, const char *key, float defaultValue);
    /* virtual slot 15 (0x598BA0; thiscall, ret 0x10; returns out): the element as a string (its slot 2), or a copy of def when missing */
    msvc6::MsvcString *GetStringIfPresent(msvc6::MsvcString *out, const char *sec, const char *key, const msvc6::MsvcString *def);
    /* 0x597DC0 (not virtual; thiscall, one stack argument: the name (std::string &), ret 4; returns eax): the name is replaced by its text
     * from the second character up to the first '>' (to the end without one), then LookupValue (slot 8) of it is the result */
    int32_t LookupDelimitedValue(msvc6::MsvcString *name);
};

static_assert(sizeof(CConfigManager) == 0x20, "CConfigManager is 0x20 bytes");
static_assert(offsetof(CConfigManager, vtable) == 0x00, "CConfigManager::vtable");
static_assert(offsetof(CConfigManager, sections) == 0x04, "CConfigManager::sections (the map)");
static_assert(offsetof(CConfigManager, list) == 0x14, "CConfigManager::list");
static_assert(offsetof(CConfigManager, sections) + offsetof(msvc6::NameMap::Map, head) == 0x08, "map head");
static_assert(offsetof(CConfigManager, sections) + offsetof(msvc6::NameMap::Map, multi) == 0x0C, "map multi");
static_assert(offsetof(CConfigManager, sections) + offsetof(msvc6::NameMap::Map, size) == 0x10, "map size");
}
/* config entry: vfunc 5 = set from a std::string */
#define ConfigEntry_SetString(e, s) ((void (CC_THISCALL *)(void *, const msvc6::MsvcString *))VFUNC(e, 5))(e, s)

void CC_THISCALL S4R_CConfigManager_Slot1(config::CConfigManager *self, const char *path); /* 0x596780 */
config::CConfigManager *CC_THISCALL S4R_CConfigManager_ScalarDeleting(config::CConfigManager *self, uint8_t flags); /* 0x599CB0 */
config::CConfigManager *CC_THISCALL S4R_CConfigManager_DeletingDtor(config::CConfigManager *self, uint8_t flags); /* 0x5963C0 */
bool CC_THISCALL S4R_CConfigManager_LoadFile(config::CConfigManager *self, const char *path, const char *section); /* 0x5966F0 */
void CC_THISCALL S4R_CConfigManager_ParseIntList(config::CConfigManager *self, const msvc6::MsvcString *text, int32_t *values, int32_t *count, const int32_t *maximum); /* 0x597B80 */
int32_t CC_STDCALL S4R_CConfigManager_ParseConfigEntry(msvc6::MsvcString *line, msvc6::MsvcString *key, msvc6::MsvcString *operand); /* 0x597600 */
msvc6::MsvcString *CC_STDCALL S4R_CConfigManager_ReadLine(msvc6::MsvcString *result, const char *text, int32_t *position, const int32_t *end); /* 0x596E70 */
msvc6::MsvcString *CC_STDCALL S4R_CConfigManager_ReadSectionName(msvc6::MsvcString *result, const char *text, int32_t *position, const int32_t *end); /* 0x596C20 */
bool CC_THISCALL S4R_CConfigManager_ParseSections(config::CConfigManager *self, const char *text, int32_t end); /* 0x596900 */
bool CC_THISCALL S4R_CConfigManager_SetCommandLine(config::CConfigManager *self, const char *section, int32_t argumentCount, char **arguments); /* 0x5963E0 */
bool CC_THISCALL S4R_CConfigManager_LoadFileSections(config::CConfigManager *self, config::CEncodedTextFile *file, const char *section); /* 0x596A70 */
void CC_THISCALL S4R_CConfigManager_SetVtableOnly(config::CConfigManager *self); /* 0x599CA0 */
void CC_THISCALL S4R_CConfigManager_DestructBody(config::CConfigManager *self); /* 0x596270 */
void CC_THISCALL S4R_CConfigManager_ParseSectionLines(config::CConfigManager *self, config::ConfigSection *section, const char *text, int32_t *position, const int32_t *end); /* 0x5970A0 */
msvc6::MsvcWString *CC_CDECL S4R_CConfigManager_CopyPlayerName(msvc6::MsvcWString *out); /* 0x4BDAE0 */

/* hook entry (thiscall, ret 4) */
int32_t CC_THISCALL S4R_CConfigManager_LookupValue(config::CConfigManager *self, const char *name); /* 0x597EF0 */

/* hook entries of the typed getters (CConfigManagerValues.cpp): thiscall, the stack arguments of each slot */
int32_t CC_THISCALL S4R_CConfigManager_GetInt(config::CConfigManager *self, const char *sec, const char *key, int32_t def); /* 0x598270 */
float CC_THISCALL S4R_CConfigManager_GetFloat(config::CConfigManager *self, const char *sec, const char *key, float def); /* 0x5985E0 */
msvc6::MsvcString *CC_THISCALL S4R_CConfigManager_GetString(config::CConfigManager *self, msvc6::MsvcString *out, const char *sec, const char *key, const msvc6::MsvcString *def); /* 0x598950 */
bool CC_THISCALL S4R_CConfigManager_HasKey(config::CConfigManager *self, const char *sec, const char *key); /* 0x598F30 */

/* hook entries of the registration and the presence getters (thiscall, the stack arguments of each address) */
void CC_THISCALL S4R_CConfigManager_RegisterTable(config::CConfigManager *self, const config::ConfigTableEntry *table, int32_t count); /* 0x598020 */
void CC_THISCALL S4R_CConfigManager_Register(config::CConfigManager *self, const char *sec, const char *key, config::CConfigVar *variable); /* 0x5990C0 */
bool CC_THISCALL S4R_CConfigManager_Save(config::CConfigManager *self, const char *sec, const char *path); /* 0x598D60 */
int32_t CC_THISCALL S4R_CConfigManager_GetIntIfPresent(config::CConfigManager *self, const char *sec, const char *key, int32_t defaultValue); /* 0x598470 */
float CC_THISCALL S4R_CConfigManager_GetFloatIfPresent(config::CConfigManager *self, const char *sec, const char *key, float defaultValue); /* 0x5987E0 */
msvc6::MsvcString *CC_THISCALL S4R_CConfigManager_GetStringIfPresent(config::CConfigManager *self, msvc6::MsvcString *out, const char *sec, const char *key, const msvc6::MsvcString *def); /* 0x598BA0 */
int32_t CC_THISCALL S4R_CConfigManager_LookupDelimitedValue(config::CConfigManager *self, msvc6::MsvcString *name); /* 0x597DC0 */
config::CConfigVar *CC_THISCALL S4R_CConfigManager_FindVar(config::CConfigManager *self, const char *sec, const char *key); /* 0x596790 */

#endif
