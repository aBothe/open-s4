/**
 * @file CConfigManager.cpp
 * @brief -
 * @details
 *   the configuration manager (Config\*.cfg), saving and reading the game settings (the configuration variables
 */

/*
 * CConfigManager.cpp - the configuration manager (Config\*.cfg), saving and reading the game settings (the configuration variables
 * are in CConfigVar.cpp)
 *
 * The game keeps its settings in a configuration manager (a singleton from
 * BaseLib holding a std::map of sections and keys). Values reach the game in
 * two ways:
 *
 *  - 219 global integer variables (CConfigVar<int>, e.g. ADVGAMESETTINGS /
 *    ShowVideos at 0x7B8E20, whose value field 0x7B8E28 decides whether the
 *    intro videos play). Each is a static C++ object: before WinMain the CRT
 *    calls a small initializer that constructs it with its section, key and
 *    default, which registers it with the manager, and registers its
 *    destructor with atexit. Loading a .cfg file later overwrites the values of
 *    the registered variables. The table of all 219 is configvars.inc.
 *  - ReadSettings (0x4E8490), called by WinMain, which copies command-line
 *    overrides, the player name and URLs into further globals.
 *
 * Config\Video.cfg holds section [ADVGAMESETTINGS]; LoadConfigFiles loads it with
 * that section name, which also makes it the file written back for that
 * section. The tokenizer, the map and the file writer are BaseLib library code
 * and are still the original (manager vtable 0x604EF0).
 */
#include "config/ConfigSectionLookup.hpp"
#include "config/CEncodedTextFile.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "util/GameHeap.hpp"
#include "config/CConfigManager.hpp"
#include "config/CConfigVar.hpp"
#include "io/CFileSystem.hpp"
#include "resources/CTextManager.hpp"
#include "msvc6_crt.h"
#include "UnwindGuard.hpp"
#include "msvc6_string.h"

using io::CFileSystem;

using config::CConfigManager;
using msvc6::CatchAllFrame;
using msvc6::MsvcString;
using msvc6::MsvcWString;
using resources::CTextManager;

extern int g_configVarsConstructed;    /* CConfigVar.cpp: how many of the variables' initializers ran */
extern const unsigned g_configVarCount; /* CConfigVar.cpp: the size of the table */

/* ------------------------------------------------------------------------ */
/* 0x5994E0 - the configuration manager singleton                            */
/* ------------------------------------------------------------------------ */

CConfigManager *CC_CDECL S4R_GetConfig()
{
    if (CConfigManager::Manager())
        return CConfigManager::Manager();

    /* The manager is a BaseLib class without RTTI; its members are original code, so the object is
     * built byte for byte as the inlined constructor does and keeps the original vtables. */
    CConfigManager *mgr = util::NewBytes<CConfigManager>(0x20);
    if (mgr) {
        mgr->vtable = CConfigManager::BaseVtable();
        msvc6::NameMap::Map &map = mgr->sections;
        map.compare = 0; /* empty comparator / allocator objects */
        map.alloc   = 0;
        map.multi   = 0;
        msvc6::NameMap::Init(map);

        /* std::list<...> (0xC bytes, the sentinel points to itself) */
        mgr->list.alloc = 0;
        mgr->list.InitEmpty();

        mgr->vtable = CConfigManager::Vtable();
    }
    CConfigManager::Manager() = mgr;
    return CConfigManager::Manager();
}

/* ------------------------------------------------------------------------ */
/* 0x4EBEC0 / 0x4EBF70 - loading Config\*.cfg                                 */
/* ------------------------------------------------------------------------ */

/* section != NULL: the file belongs to that section (it is where the section gets saved to) */
void CC_CDECL S4R_LoadConfigFile(const char *name, const char *section)
{
    char path[0x400];
    if (!name)
        return;
    crt_snprintf(path, sizeof path - 1, "Config\\%s.cfg", name);
    path[sizeof path - 1] = '\0';
    bool ok = CConfigManager::Current()->LoadFile(path, section);
    S4R_Log("config file %s%s%s: %s", path, section ? " -> " : "", section ? section : "", ok ? "loaded" : "not loaded");
}

void CC_CDECL S4R_LoadConfigFiles()
{
    /* read-only data */
    S4R_LoadConfigFile("AINames", NULL);
    S4R_LoadConfigFile("Animals", NULL);
    S4R_LoadConfigFile("Balancing", NULL);
    S4R_LoadConfigFile("Magic", NULL);
    S4R_LoadConfigFile("MainConfig", NULL);
    S4R_LoadConfigFile("Network", NULL);
    S4R_LoadConfigFile("SoundFX", NULL);
    S4R_LoadConfigFile("Soundtracks", NULL);
    S4R_LoadConfigFile("Transport", NULL);
    S4R_LoadConfigFile("WarningTypes", NULL);
    S4R_LoadConfigFile("Web", NULL);
    /* settings the game writes back */
    S4R_LoadConfigFile("GameSettings", "GAMESETTINGS");
    S4R_LoadConfigFile("MiscData2", "MISCDATA2");
    S4R_LoadConfigFile("Video", "ADVGAMESETTINGS");

    /* MiscData1 (language, manual and tips) is looked up through the game's file system */
    MsvcString path;
    path.allocator = 0;
    path.ptr       = NULL;
    path.len       = 0;
    path.res       = 0;
    bool found = ::io::CFileSystem::Current()->FindFile(&path, "Config\\MiscData1.cfg", 0x100002);
    if (found)
        CConfigManager::Current()->LoadFile(path.ptr ? path.ptr : MsvcString_Nullstr, "MISCDATA1");
    path.Free();
    S4R_Log("%d of %u config variables constructed by the rebuilt initializers; ADVGAMESETTINGS.ShowVideos = %d",
            g_configVarsConstructed, g_configVarCount, ::config::CConfigManager::PlayIntro());
}

/* 0x4EC0D0 */
bool CC_CDECL S4R_CreateTextManagerFromConfig()
{
    CTextManager::Current() = S4R_CreateTextManager(CConfigManager::Current()->GetInt("MISCDATA1", "Language", 0));
    return true;
}

/* ------------------------------------------------------------------------ */
/* 0x4BF870 - save Config\GameSettings.cfg                                    */
/* ------------------------------------------------------------------------ */

/* catch (...) emulation used by CATCH_ALL_TRY (msvc6.h): unwind the nested frames like
 * __CxxFrameHandler does and resume after the __builtin_setjmp of the frame. */
extern "C" EXCEPTION_DISPOSITION CC_CDECL S4R_CatchAllHandler(EXCEPTION_RECORD *rec, void *frame, CONTEXT *ctx, void *dispatcher)
{
    (void)ctx;
    (void)dispatcher;
    if (rec->ExceptionFlags & (EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND))
        return ExceptionContinueSearch;
    Seh_UnwindTo(frame, rec);
    __builtin_longjmp(((CatchAllFrame *)frame)->jmpBuf, 1);
}
__asm__(".safeseh _S4R_CatchAllHandler");

/* try { Config.Save("GAMESETTINGS", "Config\\GameSettings.cfg"); } catch (...) {} */
void CC_CDECL __attribute__((noinline)) S4R_SaveGameSettings()
{
    volatile CatchAllFrame frame;
    if (CATCH_ALL_TRY(frame)) {
        CConfigManager::Current()->Save("GAMESETTINGS", "Config\\GameSettings.cfg");
        CatchAll_End(frame);
    } else {
        S4R_Log("saving Config\\GameSettings.cfg failed (exception caught)");
    }
}

/* ------------------------------------------------------------------------ */
/* 0x4E8490 - ReadSettings                                                   */
/* ------------------------------------------------------------------------ */

/* 0x4BDAE0 (cdecl, one argument: the result; ret 0; returns the result). The copy of g_playerNameW as the original builds it
   inline: the allocator byte, then the buffer, length and capacity cleared, then assign(name, 0, npos) (MSVCP60). The original's
   branch for out == &g_playerNameW is left to the library's assign: no caller passes the global. */
MsvcWString *CC_CDECL CConfigManager::CopyPlayerName(MsvcWString *out)
{
    const MsvcWString *name = CConfigManager::PlayerNameW();
    out->allocator          = name->allocator;
    out->ptr                = NULL;
    out->len                = 0;
    out->res                = 0;
    MSVCP60_WAssignStr(out, name, 0, MSVCP60_Wnpos);
    return out;
}

MsvcWString *CC_CDECL S4R_CConfigManager_CopyPlayerName(MsvcWString *out)
{
    MsvcWString *result = CConfigManager::CopyPlayerName(out);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4E90A0 - the player name (by value; destroyed here, as the callee does in VC6) */
void CC_CDECL S4R_SetPlayerName(MsvcWString name)
{
    MSVCP60_WAssignStr(CConfigManager::PlayerNameW(), &name, 0, MSVCP60_Wnpos);

    const wchar_t *w = name.ptr ? name.ptr : MsvcWString_Nullstr;
    char           buf[256];
    size_t         n = crt_wcstombs(buf, w, crt_wcslen(w));
    buf[n]           = '\0';

    void      *entry = CConfigManager::Current()->GetEntry("GAMESETTINGS", "PlayerName");
    MsvcString value;
    value.Init(buf);
    ConfigEntry_SetString(entry, &value);
    value.Free();

    S4R_SaveGameSettings();
    MSVCP60_WTidy(&name, true);
}

/* 0x4E9220 - names of the computer players: "(AI) " + AINAMES.Player1..9 */
void CC_CDECL S4R_LoadAINames()
{
    int i = 0;
    for (MsvcWString *dst = CConfigManager::AiNames(); dst < CConfigManager::AiNamesEnd(); dst++) {
        char key[64];
        crt_sprintf(key, "Player%d", ++i);

        MsvcString def, name, tmp;
        def.Init("AI Player");
        CConfigManager::Current()->GetString(&name, "AINAMES", key, &def);
        def.Free();
        game_operator_plus(&tmp, "(AI) ", &name);
        MSVCP60_AssignStr(&name, &tmp, 0, MSVCP60_npos);
        tmp.Free();

        const char *src = name.ptr ? name.ptr : MsvcString_Nullstr;
        wchar_t     wide[64];
        size_t      n = crt_mbstowcs(wide, src, strlen(src));
        wide[n]       = 0;
        MSVCP60_WAssign(dst, wide, crt_wcslen(wide));
        name.Free();
    }
}

/* dst = config string (default ""); trace `missing` when `checked` is empty */
static void ReadUrl(MsvcString *dst, const char *section, const char *key, const MsvcString *checked, const char *missing)
{
    MsvcString def, value, empty;
    def.Init("");
    CConfigManager::Current()->GetString(&value, section, key, &def);
    MSVCP60_AssignStr(dst, &value, 0, MSVCP60_npos);
    value.Free();
    def.Free();

    empty.Init("");
    bool isEmpty = MSVCP60_EqStr(checked, &empty);
    empty.Free();
    if (isEmpty)
        S4R_Trace(missing);
}

void CC_CDECL S4R_ReadSettings()
{
    /* command-line overrides of settings registered as config variables */
    ::config::CConfigManager::Fullscreen()   = CConfigManager::Current()->GetInt("COMMANDLINE", "gfxfullscreen", ::config::CConfigManager::Fullscreen()) != 0;
    ::config::CConfigManager::WindowWidth()  = CConfigManager::Current()->GetInt("COMMANDLINE", "gfxwidth", ::config::CConfigManager::WindowWidth());
    ::config::CConfigManager::WindowHeight() = CConfigManager::Current()->GetInt("COMMANDLINE", "gfxheight", ::config::CConfigManager::WindowHeight());
    ::config::CConfigManager::GfxMode()      = static_cast<engine::ScreenMode::Id>(
        CConfigManager::Current()->GetInt("COMMANDLINE", "gfxmode", ::config::CConfigManager::GfxMode()));
    ::config::CConfigManager::BorderScroll() = CConfigManager::Current()->GetInt("COMMANDLINE", "borderscroll", ::config::CConfigManager::BorderScroll());
    ::config::CConfigManager::ScrollStep()   = CConfigManager::Current()->GetInt("COMMANDLINE", "scrollstepvalue", ::config::CConfigManager::ScrollStep());

    /* player name: GAMESETTINGS.PlayerName, the Windows user name instead of "Player1", -playername overrides */
    MsvcString name, def, tmp;
    name.Init("");
    def.Init("Player1");
    CConfigManager::Current()->GetString(&tmp, "GAMESETTINGS", "PlayerName", &def);
    MSVCP60_AssignStr(&name, &tmp, 0, MSVCP60_npos);
    tmp.Free();
    def.Free();
    if (MSVCP60_CompareCStr(&name, 0, name.len, "Player1", 7) == 0) {
        char  user[256];
        DWORD size = sizeof user;
        memset(user, 0, sizeof user);
        GetUserNameA(user, &size);
        if (strlen(user) != 0)
            MSVCP60_Assign(&name, user, strlen(user));
    }
    CConfigManager::Current()->GetString(&tmp, "COMMANDLINE", "playername", &name);
    MSVCP60_AssignStr(&name, &tmp, 0, MSVCP60_npos);
    tmp.Free();

    const char *src = name.ptr ? name.ptr : MsvcString_Nullstr;
    wchar_t     wide[256];
    size_t      n = crt_mbstowcs(wide, src, strlen(src));
    wide[n]       = 0;
    MsvcWString wname;
    wname.allocator = 0;
    MSVCP60_WTidy(&wname, false);
    MSVCP60_WAssign(&wname, wide, crt_wcslen(wide));
    S4R_SetPlayerName(wname); /* takes ownership */

    S4R_LoadAINames();

    ReadUrl(CConfigManager::HelpUrlEnglish(), "WEB", "HelpURLenglish", CConfigManager::HelpUrlEnglish(),
            "GameSettings.cpp: No 'HelpURLenglish' given! Check 'Web.cfg'!");
    ReadUrl(CConfigManager::NormUrlEnglish(), "WEB", "NormURLenglish", CConfigManager::NormUrlEnglish(),
            "GameSettings.cpp: No 'm_strNormURLenglish' given! Check 'Web.cfg'!");
    ReadUrl(CConfigManager::HelpUrlGerman(), "WEB", "HelpURLgerman", CConfigManager::HelpUrlGerman(),
            "GameSettings.cpp: No 'm_strHelpURLgerman' given! Check 'Web.cfg'!");
    ReadUrl(CConfigManager::NormUrlGerman(), "WEB", "NormURLgerman", CConfigManager::NormUrlGerman(),
            "GameSettings.cpp: No 'm_strNormURLgerman' given! Check 'Web.cfg'!");
    ReadUrl(CConfigManager::ManualUrl(), "MISCDATA1", "ManualURL", CConfigManager::ManualUrl(),
            "GameSettings.cpp: No 'm_strManualURL' given! Check 'Web.cfg'!");
    /* bug of the original kept: the TipsURL check tests the manual URL */
    ReadUrl(CConfigManager::TipsUrl(), "MISCDATA1", "TipsURL", CConfigManager::ManualUrl(), "GameSettings.cpp: No 'TipsURL' given! Check 'Web.cfg'!");

    S4R_SaveGameSettings();
    S4R_Log("settings read: player \"%s\", fullscreen %d, %dx%d", name.ptr ? name.ptr : "", ::config::CConfigManager::Fullscreen(),
            ::config::CConfigManager::WindowWidth(), ::config::CConfigManager::WindowHeight());
    name.Free();
}

/* 0x596780 (virtual slot 1 of VTBL_ConfigManager; thiscall, one stack argument; ret 4): slot 16 with (path, 0), its result returned */
uint32_t CConfigManager::Slot1(const char *path)
{
    return ((uint32_t (CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 16))(this, path, nullptr);
}

void CC_THISCALL S4R_CConfigManager_Slot1(CConfigManager *self, const char *path)
{
    self->Slot1(path);
    S4R_NO_TAIL_JUMP();
}

/* 0x599CB0 (thiscall, one stack argument: the flags; ret 4; returns this): the scalar deleting destructor of VTBL_ConfigManagerBase.
   The vtable is stored before the flags are tested, as in the original */
CConfigManager *CConfigManager::ScalarDeleting(uint8_t flags)
{
    vtable = BaseVtable();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

CConfigManager *CC_THISCALL S4R_CConfigManager_ScalarDeleting(CConfigManager *self, uint8_t flags)
{
    CConfigManager *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x599CA0 (thiscall, no arguments; ret 0): the base-part store of VTBL_ConfigManagerBase */
void CConfigManager::SetVtableOnly()
{
    StoreVtable(this, BaseVtable());
}

void CC_THISCALL S4R_CConfigManager_SetVtableOnly(CConfigManager *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x5963C0 (virtual slot 0 of VTBL_ConfigManager; thiscall, one stack argument: the flags; ret 4; returns this): the scalar deleting
   destructor. The body 0x596270 stores VTBL_ConfigManager and destroys the list and the map. */
CConfigManager *CConfigManager::DeletingDtor(uint8_t flags)
{
    DestructBody();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

CConfigManager *CC_THISCALL S4R_CConfigManager_DeletingDtor(CConfigManager *self, uint8_t flags)
{
    CConfigManager *r = self->DeletingDtor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x5966F0 (virtual slot 16 of VTBL_ConfigManager; thiscall, two stack arguments: the path and the section; ret 8; returns bool).
   The original frame holds a 0x18-byte string temporary at ebp-0x28 (ebp-0x10 is the saved esp): the ctor 0x5A2D50 (thiscall, one
   argument, ret 4) fills it from the path, the destructor 0x5A2FC0 (thiscall, ret 0) frees it. A catch(...) of the original that
   returns false (xor al, al) covers both the ctor, which throws for a missing file (a first start without GameSettings.cfg), and
   the core LoadFileSections (0x596A70, thiscall, the temporary and the section, ret 8, returns al). The exceptions are the game's MSVC ones, which a
   C++ catch of this DLL does not take: CATCH_ALL_TRY. */
bool CConfigManager::LoadFileImpl(const char *path, const char *section)
{
    alignas(8) unsigned char storage[sizeof(CEncodedTextFile)];
    CEncodedTextFile *const file = reinterpret_cast<CEncodedTextFile *>(storage);

    volatile bool constructed = false;
    bool ok = false;
    volatile CatchAllFrame frame;
    if (CATCH_ALL_TRY(frame)) {
        S4R_CEncodedTextFile_Construct(file, path);
        constructed = true;
        ok = LoadFileSections(file, section);
        CatchAll_End(frame);
    } else {
        ok = false;
    }

    if (constructed)
        file->Destruct();
    return ok;
}

bool CC_THISCALL S4R_CConfigManager_LoadFile(CConfigManager *self, const char *path, const char *section)
{
    bool ok = self->LoadFileImpl(path, section);
    S4R_NO_TAIL_JUMP();
    return ok;
}

/* 0x597EF0: a temporary std::string of the name, the map's lower bound (0x59A840: thiscall on the map, the result through
   the first argument, ret 8), then std::operator<(const string &, const string &) to tell an equal key from a greater one.
   The temporary is destroyed before the node is read; it is the frame's only unwind action. */
int32_t config::CConfigManager::LookupValue(const char *name)
{
    if (name == nullptr || name[0] == '\0')
        return -1;

    ValueNode *const head = sections.head;
    ValueNode *found = head;
    {
        msvc6::MsvcString key;
        key.Init(name);
        msvc6::UnwindGuard destroy([&key] { key.Free(); });

        found = msvc6::NameMap::Find(sections, key);
    }
    return found != head ? found->element.value : -1;
}

int32_t CC_THISCALL S4R_CConfigManager_LookupValue(config::CConfigManager *self, const char *name)
{
    const int32_t value = self->LookupValue(name);
    S4R_NO_TAIL_JUMP();
    return value;
}

/* our copies of the two vtables of the manager (0x604EAC and 0x604EF0 in the exe); CConfigManager_Wave11.cpp names them from its
   inline assembler */
extern "C" int CC_CDECL _purecall(); /* runtime.cpp */
extern "C" void *const S4R_CConfigManagerBaseVtable[17] = {
    reinterpret_cast<void *>(&S4R_CConfigManager_ScalarDeleting),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
};
extern "C" void *const S4R_CConfigManagerVtable[17] = {
    reinterpret_cast<void *>(&S4R_CConfigManager_DeletingDtor),
    reinterpret_cast<void *>(&S4R_CConfigManager_Slot1),
    reinterpret_cast<void *>(&S4R_CConfigManager_SetCommandLine),
    reinterpret_cast<void *>(&S4R_CConfigManager_GetInt),
    reinterpret_cast<void *>(&S4R_CConfigManager_GetFloat),
    reinterpret_cast<void *>(&S4R_CConfigManager_GetString),
    reinterpret_cast<void *>(&S4R_CConfigManager_FindVar),
    reinterpret_cast<void *>(&S4R_CConfigManager_RegisterTable),
    reinterpret_cast<void *>(&S4R_CConfigManager_LookupValue),
    reinterpret_cast<void *>(&S4R_CConfigManager_Save),
    reinterpret_cast<void *>(&S4R_CConfigManager_SectionKeyCount),
    reinterpret_cast<void *>(&S4R_CConfigManager_HasKey),
    reinterpret_cast<void *>(&S4R_CConfigManager_Register),
    reinterpret_cast<void *>(&S4R_CConfigManager_GetIntIfPresent),
    reinterpret_cast<void *>(&S4R_CConfigManager_GetFloatIfPresent),
    reinterpret_cast<void *>(&S4R_CConfigManager_GetStringIfPresent),
    reinterpret_cast<void *>(&S4R_CConfigManager_LoadFile),
};

const void *config::CConfigManager::BaseVtable() { return S4R_CConfigManagerBaseVtable; }
const void *config::CConfigManager::Vtable() { return S4R_CConfigManagerVtable; }
