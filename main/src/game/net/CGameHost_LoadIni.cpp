/* game/net/CGameHost_LoadIni.cpp - CGameHost::LoadIni: the reader of the host's internet game ini file
 *
 * 0x5754C0 (thiscall, one argument: the ini file name, relative to the current directory; ret 4; returns al = 1)
 *
 * The file is read into one buffer and searched for "Key=" lines in the order of the listing. The values are written to
 * CGameSettings::Current() and then the proc server connection is made (BBGC: CreateBBGCClient, login, proc_create_game).
 *
 * Notes on the frame of the original (the port keeps the same values):
 *   - the argument slot [ebp+8] is reused as the "IsClanGame=" flag, and [ebp+0xB] as the "SaveGameTag == 1" flag.
 *     Their first values (the argument's bytes) are never read before they are written, so the port starts them at zero.
 *   - the allocator byte of each std::string is padding; the listing stores flags there, which nothing reads.
 *   - the C++ exception of the file open is caught by type, CBBFileException (the listing's funclet at 0x575A5E).
 */
#include "config/ConfigVariables.hpp"
#include "s4.h"
#include "msvc6_string.h"
#include "msvc6_crt.h"
#include "BBSupportImports.h"
#include "Win32Imports.h"
#include "io/CFile.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CGameHost.hpp"
#include "util/BoundedCopy.hpp"
#include "util/CKeyValueText.hpp"
#include "game/AddOnFlags.hpp"
#include "game/savegame/CStateLoadGame.hpp"
#include "game/savegame/SaveFileAddOnsCheck.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "CInputProcessor.hpp"

using msvc6::CatchAllFrame;

namespace game::net {
namespace {

/* the product id of the game (0xA31AE8); the ProductID line of the ini file must carry its low byte */
const uint32_t &ProductIdGlobal() { return reinterpret_cast<const uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::GENERAL_ProductID)); }

/* The messages of the ini reader, the text of the exe at these addresses (I0 to I20 are the ids in the texts). */
const char *const kIniDamagedMessageI0 = "Error (I0) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I0) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI19 = "Error (I19) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I19) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI18 = "Error (I18) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I18) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI17 = "Error (I17) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I17) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI16 = "Error (I16) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I16) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI15 = "Error (I15) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I15) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI14 = "Error (I14) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I14) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI20 = "Error (I20) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I20) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI13 = "Error (I13) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I13) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI12 = "Error (I12) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I12) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI11 = "Error (I11) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I11) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI10 = "Error (I10) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I10) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI9 = "Error (I9) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I9) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI8 = "Error (I8) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I8) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI9A = "Error (I9A) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I9A) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI8A = "Error (I8A) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I8A) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI9C = "Error (I9C) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I9C) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI8C = "Error (I8C) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I8C) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI8B = "Error (I8B) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I8B) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI7 = "Error (I7) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I7) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI6 = "Error (I6) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I6) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kMapFileNotLoadedMessage = "The desired map file could not be loaded!\nDie gew\374nschte Karte konnte nicht geladen werden!";
const char *const kIniDamagedMessageI5 = "Error (I5) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I5) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI4 = "Error (I4) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I4) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI9B = "Error (I9B) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I9B) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI3 = "Error (I3) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I3) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI2 = "Error (I2) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I2) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";
const char *const kIniDamagedMessageI1 = "Error (I1) reading internet game description file! File seems to be damaged!\nPlease try again!\n\n\nFehler (I1) beim Einlesen der Internetspiel-Verbindungsdatei. Die Datei ist m\366glicherweise besch\344digt!\nBitte versuchen Sie es erneut!";

/* The source file of the report ("D:\Src\...\Net\GameHost.cpp"). */
const char *GameHostSourceFile()
{
    return "Net\\GameHost.cpp";
}

/* BBSupportDbgReport(1, GameHost.cpp, line, expression): an int3 when the answer is 1; the reader goes on in every case. */
void ReportIniFailure(uint32_t line, const char *expression)
{
    if (BBSupportDbgReport(1, GameHostSourceFile(), line, expression) == 1)
        __asm__ volatile("int3");
}

/* strcat(path, text) as the listing copies it: the bytes of text and its terminator at the end of path (no bound). */
void AppendText(char *path, const char *text)
{
    char *end = path;
    while (*end != 0)
        ++end;
    for (;;) {
        *end = *text;
        if (*text == 0)
            return;
        ++end;
        ++text;
    }
}

/* strlen of a key that was formatted with sprintf (the listing's repne scasb over the key) */
uint32_t KeyLength(const char *key)
{
    uint32_t length = 0;
    while (key[length] != 0)
        ++length;
    return length;
}

/* the text of a MsvcString for a call: its buffer, else the CRT's empty string (the listing's Nullstr global, then 0x6829C4) */
const char *TextOrEmpty(const char *text)
{
    if (text != nullptr)
        return text;
    const char *nullStr = static_cast<const char *>(IAT_PTR(0x005C1478u));
    return nullStr != nullptr ? nullStr : "";
}

/* releases a wide string when the scope ends: the listing's gameNameText ([ebp-0x30]) is released at every exit of the function */
struct WideStringReleaser {
    msvc6::MsvcWString *text;
    ~WideStringReleaser()
    {
        text->ReleaseShared();
    }
};

/* the destructor of the ini CFile (0x576FE6..0x577021 and 0x576F39..0x576F6A): Close again, then delimiters and name */
struct IniFileReleaser {
    io::CFile *file;
    ~IniFileReleaser()
    {
        S4R_CFile_Close(file, FILE_H, 0);
        file->delimiters.ReleaseShared();
        file->name.ReleaseShared();
    }
};

/* the destructor of the player name array (0x576F8C) */
struct PlayerNamesReleaser {
    msvc6::MsvcWString *names;
    ~PlayerNamesReleaser()
    {
        for (int32_t slot = 8; slot >= 0; --slot)
            names[slot].ReleaseShared();
    }
};

/* stores a value at a byte offset of the game record (the record is a byte layout of the original, so the fields are unaligned) */
template <typename Value>
void StoreAt(uint8_t *record, uint32_t offset, Value value)
{
    __builtin_memcpy(record + offset, &value, sizeof(Value));
}

} /* namespace */

bool CGameHost::LoadIni(const char *iniName)
{
    char drive[4];                /* _splitpath's drive (never read) */
    char directory[0x100];        /* _splitpath's directory, then the current directory */
    char fileNameOnly[0x100];     /* _splitpath's file name (never read) */
    char extension[0x100];        /* _splitpath's extension (never read) */
    char path[0x104];             /* the module file name, then the current directory and the ini file name */
    char *numberEnd = nullptr;    /* [ebp-0x18]: the end pointer of every strtol (never read) */
    char narrowName[0x400];       /* [ebp-0x9E4]: the game name as bytes (the escape loop of the proc_create_game text reads up to 0x400) */
    wchar_t wideName[0x148];      /* [ebp-0x754]: the game name as wide characters (mbstowcs) */
    char keyText[0x100];          /* [ebp-0x754] as a narrow buffer: the sprintf'd key ("PlayerIP%d=", ...) */
    msvc6::MsvcWString gameNameText;   /* [ebp-0x30]: the wide game name, assigned to CGameSettings::m_name */
    msvc6::MsvcString mapNameText;     /* [ebp-0x54]: the map name, assigned to CGameSettings::m_mapFile */
    msvc6::MsvcString mapLine;         /* [ebp-0x44]: the MapName line, then (savegame branch) the file title */
    char *afterMapName = nullptr;      /* [ebp-0x98]: the search base of the keys after MapName= (ProductID=, ...) */
    int32_t isLadderGame = 0;     /* [ebp-0x5C]: "IsLadderGame=" == 1 */
    int32_t isClanGame = 0;       /* [ebp+8]: "IsClanGame=" == 1 */
    bool isSaveGame = false;      /* [ebp+0xB]: "SaveGame=" == 1 */

    /* the module's path is split (the results are not used), then the path is the current directory + "\" + iniName */
    ((uint32_t(CC_STDCALL *)(void *, char *, uint32_t))IAT_PTR(0x005C1328u))(nullptr, path, 0x104); /* GetModuleFileNameA */
    crt_splitpath(path, drive, directory, fileNameOnly, extension);
    ((uint32_t(CC_STDCALL *)(uint32_t, char *))IAT_PTR(0x005C1360u))(0x100, directory); /* GetCurrentDirectoryA */
    util::BoundedCopy::Chars(path, directory, 0x104);
    AppendText(path, "\\"); /* "\" */
    AppendText(path, iniName);

    /* the file object: the IFile base vtable, then the name "test", the delimiters, the CFile vtable and the text mode */
    io::CFile iniFile;
    iniFile.vptr = VTBL_IFile_base;
    iniFile.name.Init("test");                       /* "test" */
    iniFile.vptr = VTBL_CFile;
    iniFile.isTextMode = 1;
    iniFile.delimiters.Init(" /\n\r\t");                  /* " /\n\r\t" */
    iniFile.msvcFile = 0;
    IniFileReleaser iniFileReleaser{&iniFile};

    msvc6::MsvcString iniPath;                                  /* [ebp-0x44] */
    iniPath.Init(path);

    /* S4R_CFile_Open(name, mode 5 (text, read), BaseLib file, line 0); a failure is traced, reported and goes on */
    {
        using msvc6::CatchTypeFrame; /* the macro names the type unqualified */
        volatile msvc6::CatchTypeFrame openFrame;
        if (CATCH_TYPE_TRY(openFrame, CBBFILEEXCEPTION_TYPE)) {
            S4R_CFile_Open(&iniFile, &iniPath, 5, FILE_H, 0);
            CatchType_End(openFrame);
            iniPath.ReleaseShared(); /* 0x57569A: not on the throw path, which resumes at 0x5756BB */
        } else {
            S4R_Trace("GameHost.cpp: Net game ini file %s could not be opened for reading!", path); /* "GameHost.cpp: Net game ini file %s could not be opened for reading!" */
            ReportIniFailure(0x45B, kIniDamagedMessageI0);
        }
    }

    /* the whole file is read into a buffer of size + 0x80 bytes, zeroed; the key-value view of the text ([ebp-0x20]) */
    const int32_t fileSize = S4R_CFile_GetSize(&iniFile);
    char *buffer = static_cast<char *>(msvc6::OperatorNew(static_cast<uint32_t>(fileSize) + 0x80));
    __builtin_memset(buffer, 0, static_cast<uint32_t>(fileSize) + 0x80);
    util::CKeyValueText keyValues;
    keyValues.text = buffer;
    S4R_CFile_Read(&iniFile, buffer, fileSize, 1, FILE_H, 0);
    S4R_CFile_Close(&iniFile, FILE_H, 0);

    /* "GameID=" must be there; its number is parsed and not kept */
    {
        char *value = crt_strstr(buffer, "GameID=");    /* "GameID=" */
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <GameID>!"); /* "...malformed in phase <GameID>!" */
            ReportIniFailure(0x477, kIniDamagedMessageI1);
        }
        crt_strtol(value + 7, &numberEnd, 10);
    }

    /* "GameName=": the line up to its "\n" is copied as wide characters (and as bytes); the wide copy is the name */
    {
        char *value = crt_strstr(buffer, "GameName=");    /* "GameName=" */
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <GameName>!"); /* "...malformed in phase <GameName>!" */
            ReportIniFailure(0x481, kIniDamagedMessageI2);
        }
        char *nameStart = value + 9;
        char *lineEnd = crt_strstr(nameStart, "\n");   /* "\n" */
        if (lineEnd == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed after phase <GameName>!"); /* "...malformed after phase <GameName>!" */
            ReportIniFailure(0x488, kIniDamagedMessageI3);
        }
        const uint32_t nameLength = static_cast<uint32_t>(lineEnd - nameStart);
        const uint32_t wideCount = static_cast<uint32_t>(crt_mbstowcs(wideName, nameStart, nameLength));
        wideName[wideCount] = 0;
        __builtin_memcpy(narrowName, nameStart, nameLength);
        narrowName[wideCount] = 0;

        gameNameText.InitEmpty();
        gameNameText.Assign(wideName, static_cast<uint32_t>(crt_wcslen(wideName)));
    }
    WideStringReleaser gameNameReleaser{&gameNameText};

    /* "SaveGame=": the tag is 0 or 1; the flag is stored in the settings below */
    {
        char *value = crt_strstr(buffer, "SaveGame=");    /* "SaveGame=" */
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <SaveGame>!"); /* "...malformed in phase <SaveGame>!" */
            ReportIniFailure(0x49C, kIniDamagedMessageI2);
        }
        const long saveGameTag = crt_strtol(value + 9, &numberEnd, 10);
        isSaveGame = (saveGameTag == 1);
        if (saveGameTag < 0 || saveGameTag > 1) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed! invalid SaveGameTag %d", static_cast<int>(saveGameTag)); /* "...invalid SaveGameTag %d" */
            ReportIniFailure(0x4A3, kIniDamagedMessageI9B);
        }
    }

    /* the flags of the settings: m_isSavegame, then "IsLadderGame=" and "IsClanGame=" (both optional, default 0) */
    game::CGameSettings::Current()->m_isSavegame = isSaveGame ? 1 : 0;
    isLadderGame = 0;
    isClanGame = 0;
    {
        char *value = crt_strstr(buffer, "IsLadderGame=");    /* "IsLadderGame=" */
        if (value != nullptr)
            isLadderGame = (crt_strtol(value + 13, &numberEnd, 10) == 1) ? 1 : 0;
    }
    {
        char *value = crt_strstr(buffer, "IsClanGame=");    /* "IsClanGame=" */
        if (value != nullptr)
            isClanGame = (crt_strtol(value + 11, &numberEnd, 10) == 1) ? 1 : 0;
    }

    /* "MapName=": the line up to its "\n" is the map name; the line is ended by a zero while it is copied */
    mapNameText.InitEmpty();
    {
        char *value = crt_strstr(buffer, "MapName=");    /* "MapName=" */
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <MapName>!"); /* "...malformed in phase <MapName>!" */
            ReportIniFailure(0x4CF, kIniDamagedMessageI4);
        }
        char *nameStart = value + 8;
        afterMapName = nameStart;
        char *lineEnd = crt_strstr(nameStart, "\n");   /* "\n" */
        if (lineEnd == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed after phase <MapName>!"); /* "...malformed after phase <MapName>!" */
            ReportIniFailure(0x4D6, kIniDamagedMessageI5);
        }
        *lineEnd = 0;
        mapLine.Init(nameStart);
        mapNameText.Assign(mapLine);
        mapLine.ReleaseShared();
        *lineEnd = 0x0A;
    }

    if (!game::CGameSettings::Current()->m_isSavegame) {
        /* the map name is stored in m_mapFile, then the map is loaded (CGameSettings::LoadMap, ret 0x34) */
        game::CGameSettings *settings = game::CGameSettings::Current();
        settings->m_mapFile.Assign(mapNameText);
        msvc6::MsvcString mapNameArgument;
        mapNameArgument.InitEmpty();
        mapNameArgument.Assign(settings->m_mapFile);
        /* LoadMap(name, human 0, hostAddress 0, preview 1, checksums 1, setup 0, aiType -1, mode -1, twoPlayers = ladder,
         * notTwo = clan); the callee owns the name argument */
        const bool loaded = settings->LoadMap(mapNameArgument, 0, 0, 1, 1, 0, -1, -1, isLadderGame, isClanGame);
        if (!loaded) {
            ReportIniFailure(0x4E3, kMapFileNotLoadedMessage); /* "map file could not be loaded" */
        }
        game::CGameSettings::Current()->m_name.Assign(gameNameText);
        /* 0x575B26 is shared by both branches; the tail (BBGC) is at 0x575D2F, see the next block */
    } else {
        /* the savegame branch (0x575B4D): the file title of the map line is the save's name: "Save\" + title + ".exe" */
        S4R_FileTitle(&mapLine, &mapNameText);      /* FileTitle(out, path): the listing pushes -0x44 as out, -0x54 as path */
        msvc6::MsvcString titleWithExe;             /* the title + ".exe" (the listing appends in place to -0x44) */
        msvc6::OperatorPlusCStr(&titleWithExe, &mapLine, ".exe"); /* ".exe" */
        mapLine.ReleaseShared();

        /* the header object: CGameChunkGeneral, 0x858 bytes, with the vtable 0x5D91B0 at +0 (the rest is filled by the reader) */
        alignas(8) uint8_t saveHeader[0x858];
        __builtin_memset(saveHeader, 0, sizeof(saveHeader));
        *reinterpret_cast<uint32_t *>(saveHeader) = 0x005D91B0u;

        if (!S4R_CheckSaveFileAddOns(titleWithExe.CStr(), saveHeader)) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed after phase <MapName>, can't load %s!", titleWithExe.CStr()); /* "...malformed after phase <MapName>, can't load %s!" */
            ReportIniFailure(0x4F2, kMapFileNotLoadedMessage);
        }

        /* the path "Save\" + title.exe; the settings are read from the save's header (S4R_ReadSaveSettings, 0x4E69F0) */
        msvc6::MsvcString saveFolder;               /* [ebp-0x140]: "Save\" */
        saveFolder.Init("Save\\");
        msvc6::MsvcString savePath;                 /* [ebp-0x150] */
        msvc6::OperatorPlusString(&savePath, &saveFolder, &titleWithExe);
        S4R_ReadSaveSettings(&savePath, game::CGameSettings::Current(), saveHeader);
        savePath.ReleaseShared();
        saveFolder.ReleaseShared();
        titleWithExe.ReleaseShared();
    }
    mapNameText.ReleaseShared();

    /* the flags of the map load are stored: isLadderGame = IsLadderGame, m_usePlayerName2 (+0x4AC) = IsClanGame */
    game::CGameSettings *settings = game::CGameSettings::Current();
    settings->isLadderGame = static_cast<uint8_t>(isLadderGame);
    settings->m_usePlayerName2 = static_cast<uint8_t>(isClanGame);

    /* "ProductID=": searched after the MapName line; its low byte must be the product id at 0x00A31AE8 */
    {
        char *value = crt_strstr(afterMapName, "ProductID=");    /* "ProductID=" */
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <ProductID>!"); /* "...malformed in phase <ProductID>!" */
            ReportIniFailure(0x502, kIniDamagedMessageI6);
        }
        const uint32_t productId = static_cast<uint32_t>(crt_strtol(value + 10, &numberEnd, 10)) & 0xFF;
        if (productId != ProductIdGlobal()) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase! Wrong Product ID %d!", static_cast<int>(productId)); /* "...Wrong Product ID %d!" */
            ReportIniFailure(0x50C, kIniDamagedMessageI7);
        }
    }

    /* "GameMode=": searched from the start of the buffer; valid values are 1 to 5 */
    {
        char *value = crt_strstr(buffer, "GameMode=");          /* "GameMode=" */
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <GameMode>!"); /* "...malformed in phase <GameMode>!" */
            ReportIniFailure(0x515, kIniDamagedMessageI8B);
        }
        settings->m_30c = static_cast<int>(crt_strtol(value + 9, &numberEnd, 10));
        if (settings->m_30c <= 0 || settings->m_30c >= 6) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed! invalid game mode %d", settings->m_30c); /* "...invalid game mode %d" */
            ReportIniFailure(0x51C, kIniDamagedMessageI9B);
        }
    }

    /* "Resources=": stored as the resource value + 1 (m_mapData28); valid values are 1 to 3 */
    {
        char *value = crt_strstr(buffer, "Resources=");          /* "Resources=" */
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <Resources>!"); /* "...malformed in phase <Resources>!" */
            ReportIniFailure(0x525, kIniDamagedMessageI8C);
        }
        settings->m_mapData28 = static_cast<int>(crt_strtol(value + 10, &numberEnd, 10)) + 1;
        if (settings->m_mapData28 < 1 || settings->m_mapData28 > 3) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed! invalid game mode %d", settings->m_30c); /* the listing prints the game mode here */
            ReportIniFailure(0x52C, kIniDamagedMessageI9C);
        }
    }

    /* "NumberOfTeams=": read unless the game mode is 2; valid values are 2 to 8 */
    {
        char *value = crt_strstr(buffer, "NumberOfTeams=");          /* "NumberOfTeams=" */
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <NumOfTeams>!"); /* "...malformed in phase <NumOfTeams>!" */
            ReportIniFailure(0x535, kIniDamagedMessageI8A);
        }
        if (settings->m_30c != 2)
            settings->m_teamCount = static_cast<int>(crt_strtol(value + 14, &numberEnd, 10));
        if (settings->m_teamCount < 2 || settings->m_teamCount > 8) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed! Too many Teams %d", settings->m_teamCount); /* "...Too many Teams %d" */
            ReportIniFailure(0x541, kIniDamagedMessageI9A);
        }
    }

    /* "NumberOfPlayers=" (0x575FCA): the count from the file; the player loop below runs over it (kept in [ebp-0x98]) */
    int32_t numberOfPlayers = 0;
    {
        char *value = crt_strstr(buffer, "NumberOfPlayers=");
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <NumberOfPlayers>!"); /* "...malformed in phase <NumberOfPlayers>!" */
            ReportIniFailure(0x54A, kIniDamagedMessageI8);
        }
        numberOfPlayers = static_cast<int32_t>(crt_strtol(value + 16, &numberEnd, 10));
    }

    /* the players of the session (m_sessionPlayerCount): the file's count when the game is no savegame and is a clan game
     * or has m_318 and m_317 set; else m_playerCount. m_playerCount takes it unless the game mode is 2 */
    if (settings->m_isSavegame == 0 && (isClanGame != 0 || (settings->m_318 != 0 && settings->m_317 != 0)))
        settings->m_sessionPlayerCount = numberOfPlayers;
    else
        settings->m_sessionPlayerCount = settings->m_playerCount;
    if (settings->m_30c != 2)
        settings->m_playerCount = settings->m_sessionPlayerCount;
    if (settings->m_sessionPlayerCount < 2 || settings->m_sessionPlayerCount > 8) {
        S4R_Trace("GameHost.cpp: Internet game ini file malformed! Too many players %d", settings->m_sessionPlayerCount); /* "...Too many players %d" */
        ReportIniFailure(0x567, kIniDamagedMessageI9);
    }

    /* "IsTrojan=" (optional): its value is or-ed into addOnFlags and copied to the add-on flags (0xA15880) */
    {
        char *value = crt_strstr(buffer, "IsTrojan=");
        if (value != nullptr) {
            const int32_t trojan = static_cast<int32_t>(crt_strtol(value + 9, &numberEnd, 10));
            settings->addOnFlags = static_cast<uint8_t>(settings->addOnFlags | static_cast<uint8_t>(trojan));
            AddOnFlags::Bits() = settings->addOnFlags;
        }
    }

    /* the player arrays: playerAddresses (ebp-0x778, nine dwords, zeroed) and the nine wide names (ebp-0x130, constructed
     * here; destroyed at the end of the function in the listing) */
    int32_t playerAddresses[9] = {};
    msvc6::MsvcWString playerNameWide[9];
    for (int32_t slot = 0; slot < 9; ++slot)
        playerNameWide[slot].InitEmpty();
    PlayerNamesReleaser playerNamesReleaser{playerNameWide};

    /* the player loop: playerIndex is the listing's [ebp+8] (the offset into the settings arrays is 0xA4 + 4 * playerIndex) */
    for (int32_t playerIndex = 0; playerIndex < numberOfPlayers; ++playerIndex) {
        /* PlayerIP%d=: the address text of the player (key length 11, the value starts at key + 10); the line is ended by a
         * zero while it is copied; the engine (CGameHost +0xC4) turns the text into the address: vfunc slot 16 (offset 0x40) */
        crt_sprintf(keyText, "PlayerIP%d=", playerIndex);
        char *ipValue = crt_strstr(buffer, keyText);
        if (ipValue == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <PlayerIP%d>!", playerIndex); /* "...malformed in phase <PlayerIP%d>!" */
            ReportIniFailure(0x589, kIniDamagedMessageI10);
        }
        char *ipEnd = crt_strstr(ipValue, "\n");
        if (ipEnd == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed after phase <PlayerIP%d>!", playerIndex); /* "...malformed after phase <PlayerIP%d>!" */
            ReportIniFailure(0x58F, kIniDamagedMessageI11);
        }
        *ipEnd = 0;
        msvc6::MsvcString ipText;                       /* the by-value argument of the engine call (listing: at esp) */
        ipText.Init(ipValue + 10);
        void *engine = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xC4);
        /* TODO check: MsvcString by value in a thiscall (callee pops 0x10, as the listing's ret 0x10 shows) */
        const uint32_t playerAddress = reinterpret_cast<uint32_t (CC_THISCALL *)(void *, msvc6::MsvcString)>(VFUNC(engine, 16))(engine, ipText);
        playerAddresses[playerIndex] = static_cast<int32_t>(playerAddress);
        if (settings->m_isSavegame == 0)
            settings->m_address[playerIndex] = static_cast<int32_t>(playerAddress);
        *ipEnd = 0x0A;

        /* PlayerName%d=: the wide name of the player (the key is taken as 12 characters, the value starts at key + 12;
         * the value is the text up to its "\n") */
        crt_sprintf(keyText, "PlayerName%d=", playerIndex);
        char *nameValue = crt_strstr(buffer, keyText);
        if (nameValue == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <PlayerName%d>!", playerIndex); /* "...malformed in phase <PlayerName%d>!" */
            ReportIniFailure(0x5A2, kIniDamagedMessageI12);
        }
        char *nameEnd = crt_strstr(nameValue, "\n");
        if (nameEnd == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed after phase <PlayerName%d>!", playerIndex); /* "...malformed after phase <PlayerName%d>!" */
            ReportIniFailure(0x5A8, kIniDamagedMessageI13);
        }
        const uint32_t nameLength = static_cast<uint32_t>(nameEnd - (nameValue + 12));
        const uint32_t nameWideCount = static_cast<uint32_t>(crt_mbstowcs(wideName, nameValue + 12, nameLength));
        wideName[nameWideCount] = 0;
        msvc6::MsvcWString nameCopy;                    /* [ebp-0x54] */
        nameCopy.InitEmpty();
        nameCopy.Assign(wideName, static_cast<uint32_t>(crt_wcslen(wideName)));
        playerNameWide[playerIndex].Assign(nameCopy);

        /* PlayerID%d=: the database id of the player (key length 11, value at key + 10) */
        crt_sprintf(keyText, "PlayerID%d=", playerIndex);
        char *idValue = crt_strstr(buffer, keyText);
        if (idValue == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <PlayerID%d>!", playerIndex); /* "...malformed in phase <PlayerID%d>!" */
            ReportIniFailure(0x5B8, kIniDamagedMessageI20);
        }
        settings->m_dbPlayerId[playerIndex] = static_cast<int32_t>(crt_strtol(idValue + 10, &numberEnd, 10));

        /* the team of the player: kept when below m_teamCount (unsigned), else playerIndex % m_teamCount */
        if (static_cast<uint32_t>(settings->m_team[playerIndex]) >= static_cast<uint32_t>(settings->m_teamCount))
            settings->m_team[playerIndex] = static_cast<int32_t>(static_cast<uint32_t>(playerIndex) % static_cast<uint32_t>(settings->m_teamCount));

        /* ClanShortcut%d= (0x57649D): only when m_usePlayerName2 (+0x4AC) is set; the value starts at key + 14 and is
         * stored with SetPlayerName2 */
        if (settings->m_usePlayerName2 != 0) {
            crt_sprintf(keyText, "ClanShortcut%d=", playerIndex);
            char *shortcutValue = crt_strstr(buffer, keyText);
            if (shortcutValue == nullptr) {
                S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <PlayerIP%d>!", playerIndex); /* "...malformed in phase <PlayerIP%d>!" (the listing's text) */
                ReportIniFailure(0x5CA, kIniDamagedMessageI10);
            }
            char *shortcutEnd = crt_strstr(shortcutValue, "\n");
            if (shortcutEnd == nullptr) {
                S4R_Trace("GameHost.cpp: Internet game ini file malformed after phase <PlayerIP%d>!", playerIndex); /* "...malformed after phase <PlayerIP%d>!" (the listing's text) */
                ReportIniFailure(0x5D0, kIniDamagedMessageI11);
            }
            const uint32_t shortcutLength = static_cast<uint32_t>(shortcutEnd - (shortcutValue + 14));
            const uint32_t shortcutWideCount = static_cast<uint32_t>(crt_mbstowcs(wideName, shortcutValue + 14, shortcutLength));
            wideName[shortcutWideCount] = 0;
            msvc6::MsvcWString shortcutWide;        /* [ebp-0x44] */
            shortcutWide.InitEmpty();
            shortcutWide.Assign(wideName, static_cast<uint32_t>(crt_wcslen(wideName)));
            settings->SetPlayerName2(playerIndex, shortcutWide);
            shortcutWide.ReleaseShared();
        }

        /* the name copy of the iteration is released here (the listing's 0x576610 is the common exit of the body) */
        nameCopy.ReleaseShared();
    } /* the player loop: [ebp+8] (playerIndex) and [ebp-0x5C] / [ebp-0x9C] (the offsets) step on; the bound is numberOfPlayers */

    /* "LocalPlayerSlot=" (0x576678): CKeyValueText::ParseInt with the fallback -1 */
    const int32_t localSlot = keyValues.ParseInt("LocalPlayerSlot=", -1);
    void *engine = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xC4);
    int32_t localPlayer = localSlot;   /* the listing's edi */
    if (localSlot >= 0 && localSlot < 8) {
        /* the slot is taken: vfunc slot 17 (offset 0x44) of the engine with its address */
        reinterpret_cast<void (CC_THISCALL *)(void *, int32_t)>(VFUNC(engine, 17))(engine, playerAddresses[localSlot]);
    } else {
        /* no valid slot: the first player whose address the engine accepts (vfunc slot 15, offset 0x3C) is the local one */
        if (localSlot >= 8)
            localPlayer = -1;
        for (int32_t searchIndex = 0; searchIndex < numberOfPlayers; ++searchIndex) {
            if (reinterpret_cast<uint8_t (CC_THISCALL *)(void *, int32_t)>(VFUNC(engine, 15))(engine, playerAddresses[searchIndex]) != 0) {
                localPlayer = searchIndex;
                break;
            }
        }
    }
    /* the local player's name (when it has one) is set */
    if (localPlayer >= 0 && playerNameWide[localPlayer].len != 0) {
        msvc6::MsvcWString localName;
        localName.InitEmpty();
        localName.Assign(playerNameWide[localPlayer]);
        S4R_SetPlayerName(localName);
    }
    settings->m_hostAddress = playerAddresses[0];
    if (localPlayer == 0) {
        settings->isHost = 1;
        /* a savegame stores the host's address at the local player's index (m_localPlayerIndex, a signed byte: 0xFF is -1) */
        if (settings->m_isSavegame != 0)
            settings->m_address[static_cast<int8_t>(settings->m_localPlayerIndex)] = playerAddresses[0];
    }
    if (settings->m_30c == 2)
        settings->m_sessionPlayerCount = settings->m_playerCount;

    /* "SessionID=" (0x57678C): copied into m_2dc (the line is ended by a zero while it is copied) */
    {
        char *value = crt_strstr(buffer, "SessionID=");
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <SessionID>!"); /* "...malformed in phase <SessionID>!" */
            ReportIniFailure(0x612, kIniDamagedMessageI14);
        }
        char *lineEnd = crt_strstr(value, "\n");
        if (lineEnd == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed after phase <SessionID>!"); /* "...malformed after phase <SessionID>!" */
            ReportIniFailure(0x618, kIniDamagedMessageI15);
        }
        *lineEnd = 0;
        settings->m_2dc.Assign(value + 10);
        *lineEnd = 0x0A;
    }

    /* "ProcedureServer=" (0x576877): copied into m_2ec */
    {
        char *value = crt_strstr(buffer, "ProcedureServer=");
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <ProcedureServer>!"); /* "...malformed in phase <ProcedureServer>!" */
            ReportIniFailure(0x624, kIniDamagedMessageI16);
        }
        char *lineEnd = crt_strstr(value, "\n");
        if (lineEnd == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed after phase <ProcedureServer>!"); /* "...malformed after phase <ProcedureServer>!" */
            ReportIniFailure(0x62A, kIniDamagedMessageI17);
        }
        *lineEnd = 0;
        settings->m_2ec.Assign(value + 16);
        *lineEnd = 0x0A;
    }

    /* "ProcedureServerPort=" (0x576944): the port, a 16-bit value at procedureServerPort (the listing's key length: 20) */
    {
        char *value = crt_strstr(buffer, "ProcedureServerPort=");
        if (value == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed in phase <g_szProcServerPort>!"); /* "...malformed in phase <g_szProcServerPort>!" */
            ReportIniFailure(0x634, kIniDamagedMessageI18);
        }
        char *lineEnd = crt_strstr(value, "\n");
        if (lineEnd == nullptr) {
            S4R_Trace("GameHost.cpp: Internet game ini file malformed after phase <g_szProcServerPort>!"); /* "...malformed after phase <g_szProcServerPort>!" */
            ReportIniFailure(0x63A, kIniDamagedMessageI19);
        }
        *lineEnd = 0;
        settings->procedureServerPort = static_cast<uint16_t>(crt_strtol(value + 20, &numberEnd, 10));
        *lineEnd = 0x0A;
    }

    /* "GameHost.cpp: Host is %s": the host's name text from the engine (vfunc slot 11, offset 0x2C) of m_hostAddress */
    {
        void *engineForHost = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xC4);
        const char *hostText = reinterpret_cast<const char *(CC_THISCALL *)(void *, int32_t)>(VFUNC(engineForHost, 11))(
            engineForHost, settings->m_hostAddress);
        S4R_Trace("GameHost.cpp: Host is %s", hostText);
    }
    settings->openSlotCount = 0;
    if (settings->m_usePlayerName2 != 0)
        settings->m_317 = 0;

    /* "PlayerTeam%d=" (0x576A5A): for each session player (m_sessionPlayerCount, saved), the team when the value is 0 or more */
    {
        const int32_t sessionCount = settings->m_sessionPlayerCount;
        for (int32_t teamIndex = 0; teamIndex < sessionCount; ++teamIndex) {
            crt_sprintf(keyText, "PlayerTeam%d=", teamIndex);   /* "PlayerTeam%d=" */
            char *teamValue = crt_strstr(buffer, keyText);
            if (teamValue != nullptr) {
                const int32_t team = static_cast<int32_t>(crt_strtol(teamValue + KeyLength(keyText), &numberEnd, 10));
                if (team >= 0)
                    settings->m_team[teamIndex] = team;
            }
        }
    }

    /* the race of each random-race player is 0; each player of type 0 counts once more in openSlotCount (0x576ACD).
     * The listing's [ebp+8] is the offset cursor of the PlayerTeam loop, left at 0x80 + 4 * count; proc_create_game writes the
     * game id there on success, and every other path stores the cursor as m_dbGameId */
    int32_t procedureGameId = 0x80 + 4 * settings->m_sessionPlayerCount;
    for (int32_t slot = 0; slot < settings->m_sessionPlayerCount; ++slot) {
        if (settings->m_isRandomRace[slot] != 0)
            settings->m_race[slot] = 0;
        if (settings->m_playerType[slot] == 0)
            settings->openSlotCount += 1;
    }
    settings->m_gameMode = 2;
    settings->m_4a7 = 1;

    /* the host's own engine answers whether the host address is local (vfunc slot 15, offset 0x3C): then this machine is the
     * host: isHost (+8) = 1, b09 (+9) = 0, and 0x3EF and 0x41B go to sendTarget (0x576B1B). Else the proc server path (0x576B78). */
    void *hostEngine = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xC4);
    if (reinterpret_cast<uint8_t (CC_THISCALL *)(void *, int32_t)>(VFUNC(hostEngine, 15))(hostEngine, settings->m_hostAddress) != 0) {
        void *sendTargetForHost = this->sendTarget;
        this->b09 = 0;
        this->isHost = 1;
        S4R_ListDispatch(sendTargetForHost, 0x3EF, 0);
        S4R_ListDispatch(this->sendTarget, 0x41B, 0);
    } else {
        /* 0x576B78: Sleep(0x7D0); the game record (0x169 bytes, the listing's ProcCreate struct at [ebp-0x8E4]) is built, queued
         * with QueueListB, and the messages 0x3F0 and 0x400 go to sendTarget with isHost = 0 and b09 = 1 */
        ((void(CC_STDCALL *)(uint32_t))IAT_PTR(0x005C137Cu))(0x7D0); /* Sleep */
        uint8_t gameRecord[0x169] = {};
        StoreAt<uint32_t>(gameRecord, 0x00, static_cast<uint32_t>(settings->m_hostAddress));
        gameRecord[0x04] = 1;
        StoreAt<uint32_t>(gameRecord, 0x05, timeGetTime());
        /* the game name as wide characters (0x40 of them) from m_name, and the map file as bytes (0x100) from m_mapFile */
        const uint16_t *gameNameSource = reinterpret_cast<const uint16_t *>(settings->m_name.ptr != nullptr
                                                                          ? settings->m_name.ptr
                                                                          : IAT_PTR(0x005C14D8u));
        util::BoundedCopy::Chars(reinterpret_cast<char *>(gameRecord + 0x49), TextOrEmpty(settings->m_mapFile.ptr), 0x100);
        util::BoundedCopy::Words(reinterpret_cast<uint16_t *>(gameRecord + 0x09), gameNameSource, 0x40);
        StoreAt<int32_t>(gameRecord, 0x149, settings->m_mapChecksum);
        StoreAt<int32_t>(gameRecord, 0x14D, settings->m_mapFileSize);
        gameRecord[0x151] = 0;
        StoreAt<int32_t>(gameRecord, 0x152, settings->m_sessionPlayerCount);
        StoreAt<int32_t>(gameRecord, 0x156, settings->m_sessionPlayerCount);
        StoreAt<int32_t>(gameRecord, 0x15B, settings->m_dbGameId);
        StoreAt<uint32_t>(gameRecord, 0x15F, settings->m_4a8);
        gameRecord[0x163] = settings->m_isSavegame;
        StoreAt<int32_t>(gameRecord, 0x164, settings->m_298);
        S4R_CGameHost_QueueListB(this, gameRecord);

        void *target = this->sendTarget;
        this->b09 = 1;
        this->isHost = 0;
        S4R_ListDispatch(target, 0x3F0, 0);
        S4R_ListDispatch(this->sendTarget, 0x400, 0);
    }

    /* 0x576CA1: the runtime check; the old BBGC client (0xA31AF0) is deleted, and a new one is created (IAT 0x5C17EC) */
    S4R_CStateLobbyGameSettings_CheckRtCompiler();
    if (DatabaseConnection() != nullptr) {
        msvc6::OperatorDelete(DatabaseConnection());
        DatabaseConnection() = nullptr;
    }
    DatabaseConnection() = ((void *(CC_STDCALL *)(void))IAT_PTR(0x005C17ECu))(); /* CreateBBGCClient */

    /* the exit of 0x576F77: m_dbGameId = the game id of proc_create_game (the listing's [ebp+8]) when it is above 0, else 0 */
    const auto storeProcedureGameId = [&]() {
        settings->m_dbGameId = procedureGameId > 0 ? procedureGameId : 0;
    };

    if (DatabaseConnection() == nullptr) {
        /* 0x576CD1: no client; the error is traced. A host goes to the store of the game id (0x576CE9 to 0x576F71). */
        BBSupportTracePrint(1, "BBGC: Error opening connection to ProcServer!"); /* "BBGC: Error opening connection to ProcServer!" */
        if (this->isHost != 0)
            storeProcedureGameId();
        return true;
    }

    /* 0x576DD0: the connection to the proc server: vfunc slot 1 (offset 4) with the client, the ProcedureServer text (or the
     * empty string) and the port (procedureServerPort). Failure: trace, and the end without the store (0x576FE6). */
    void *bbgc = DatabaseConnection();
    if (reinterpret_cast<uint8_t (CC_STDCALL *)(void *, const char *, uint32_t)>(VFUNC(bbgc, 1))(
            bbgc, TextOrEmpty(settings->m_2ec.ptr), settings->procedureServerPort) == 0) {
        BBSupportTracePrint(1, "BBGC: Error opening connection to ProcServer!"); /* "BBGC: Error opening connection to ProcServer!" */
        return true;
    }

    /* 0x576E81: login: vfunc slot 2 (offset 8) with the client and the SessionID text (m_2dc). Failure: trace, end. */
    if (reinterpret_cast<uint8_t (CC_STDCALL *)(void *, const char *)>(VFUNC(bbgc, 2))(bbgc, TextOrEmpty(settings->m_2dc.ptr)) == 0) {
        BBSupportTracePrint(1, "BBGC: Error login to ProcServer!"); /* "BBGC: Error login to ProcServer!" */
        return true;
    }

    /* 0x576CDE: a client (not a host) goes to the end; a savegame goes to the store of the game id (0x576F77) */
    if (this->isHost == 0)
        return true;
    if (settings->m_isSavegame != 0) {
        storeProcedureGameId();
        return true;
    }

    /* 0x576D09: the game name (narrowName) is copied into sqlEscaped with ' replaced by " (at most 0x400 characters) */
    char sqlEscaped[0x400];       /* [ebp-0x163C] */
    char sqlStatement[0x400];     /* [ebp-0x1A3C] */
    for (uint32_t index = 0; index < 0x400; ++index) {
        const char character = narrowName[index];
        sqlEscaped[index] = character;
        if (character == 0)
            break;
        if (character == '\'')
            sqlEscaped[index] = '"';
    }

    /* 0x576D32: the map file test: vfunc slot 8 (offset 0x20) of the object at 0x65D6D0, with &m_mapFile and 0; the value is
     * 1 when it is false, 2 when it is true (0x576D48) */
    CRandomMaps *const mapObject = static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0());
    const uint8_t mapFileTest = mapObject->CallSlot8(&settings->m_mapFile, 0);
    const int32_t mapFileTestValue = mapFileTest != 0 ? 2 : 1;

    /* the statement: "{ ? = CALL proc_create_game( '%s', %d, %d, %d, %d, %d, %d, %d, %d, '' ) }" with the escaped name, 3, 0,
     * the test value, IsClanGame (m_usePlayerName2), the ladder flag (isLadderGame), 0, 0 and m_mapChecksum (0x576D83..0x576D8F) */
    crt_sprintf(sqlStatement, "{ ? = CALL proc_create_game( '%s', %d, %d, %d, %d, %d, %d, %d, %d, '' ) }", sqlEscaped, 3, 0, mapFileTestValue, settings->m_usePlayerName2 != 0 ? 1 : 0,
                settings->isLadderGame != 0 ? 1 : 0, 0, 0, settings->m_mapChecksum);

    /* proc_create_game: vfunc slot 3 (offset 0xC) with the client, the statement and &game id (listing [ebp+8]); the
     * game id is stored in any case (0x576F6F), an error is traced first (0x576DB6) */
    bbgc = DatabaseConnection();
    if (reinterpret_cast<uint8_t (CC_STDCALL *)(void *, const char *, int32_t *)>(VFUNC(bbgc, 3))(bbgc, sqlStatement, &procedureGameId) == 0)
        BBSupportTracePrint(1, "BBGC: Error for proc_create_game!"); /* "BBGC: Error for proc_create_game!" */
    storeProcedureGameId();
    return true;
}

} /* namespace game::net */

/* the hook entry (0x5754C0, thiscall, ret 4): the member is called with the host as this */
bool CC_THISCALL S4R_CGameHost_LoadIni(game::net::CGameHost *self, const char *iniName)
{
    return self->LoadIni(iniName);
}
