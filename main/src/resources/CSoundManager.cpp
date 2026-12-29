/**
 * @file CSoundManager.cpp
 * @brief CSoundManager
 * @details
 *   the sound part of the game: CSoundManager (SoundManager.cpp of the original, the object
 */

/*
 * CSoundManager.cpp - the sound part of the game: CSoundManager (SoundManager.cpp of the original, the object
 * at resources::CSoundManager::Current()) and the creation of the sound engine
 *
 *   0x4EC7B0  create SoundEngine.dll's ISoundEngine (22050 Hz, voice chat) -> engine::ISoundEngine::Current()
 *   0x4ECB50  create the CSoundManager and open snd\0.sil / snd\0.snd     -> resources::CSoundManager::Current()
 *   0x4F3380  constructor, 0x4F3410 destructor, 0x4F4690 OpenSoundFiles
 *   0x4F3680  PlaySoundFX: a random sample of a sound id from memory; 0x4F35F0 at a map position,
 *             0x4F3640 a GUI sound (0x5723D0 picks one of six), 0x4F35B0 the volume formula,
 *             0x4F4B20 volume and pan of a map position (distance from the screen centre, zoom)
 *   0x4F43D0  PlayMusic: load the playlists of a race (0x4F3C10, 0x4F3C80, from the SOUNDTRACKS
 *             config sections) or of the mp3 files of a folder (0x4F38D0, via 0x4F38B0), start one
 *   0x4F44F0  switch the playlist (settle / fight / dark land, chosen by CLogic, CLogic.cpp)
 *   0x4F4C60  Update, once per game tick: the six ambient sounds of the 16x16 map sector at the
 *             screen centre fade in and out
 *   0x4F37A0 speech files, 0x4F37D0 / 0x4F3840 volumes, 0x4F4450 / 0x4F4470 / 0x4F44D0 stopping,
 *   0x4F4B00 IsRunning
 *
 * SoundEngine.dll itself is not part of S4_Main and stays as it is. The C++ try/catch blocks of the
 * original (catch (CBBFileException&) around the file functions) are emulated with CATCH_TYPE_TRY.
 * Volumes are computed with the original's x87 instructions and its _ftol, so the rounding is the same.
 *
 * 0x4F3660 (a looping GUI sound), 0x4F4660 (fade), 0x4F4AE0 (pause) are in CSoundManager_Sweep9.cpp: nothing calls them.
 * 0x4F4520 (cross-fade) and 0x4F45C0 (fade a sound in) are in CSoundManager_Fade.cpp.
 */
#include "game/map/MapVisibility.hpp"
#include "s4.h"
#include "util/SAppGlobals.hpp"
#include "game/map/MapSector.hpp"
#include "util/GameHeap.hpp"
#include "util/MessageBox.hpp"
#include "util/Ftol.hpp"

#include "io/CFile.hpp"
#include "resources/CSoundManager.hpp"
#include "msvc6.h"
#include "engine/ISoundEngine.hpp"

#include "io/CFileEx.hpp"
#include "config/CConfigManager.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/CStateGame.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"

using io::CFileEx;

using io::CFile;
using resources::CSoundManager;
using msvc6::CatchTypeFrame;
using engine::ISoundEngine;
using msvc6::MsvcString;

#define SOUNDMANAGER_CPP "Main\\SoundManager.cpp"


/* the sound ids (0x6D of them): samples first .. first + count - 1 of snd\0.snd */
namespace resources {
struct SoundFxEntry { unsigned first, count, unused; };
}
#define SOUND_FX_COUNT    0x6D
/* the float constants of the exe's data (never written): 1e-6 (the product of four 0..100 factors), 0.01 and 20.0 */
static const float kVolumeScale = 9.999999974752427e-07f; /* 1e-6 */
static const float kPercent = 0.009999999776482582f; /* 0.01 */
static const float kZoomBase = 20.0f; /* 20.0 */

/* music: the names of the six playlists */

/* the six ambient sounds of Update: a bit of the map sector's ambient flags (low byte of the dword),
   the sound id, and the sample playing */
namespace resources {
struct AmbientSlot {
    int      index;      /* 0..5, not used */
    unsigned handle;     /* -1: none */
    uint8_t  fadingOut;  /* fading to silence (the sector lost the flag) */
    uint8_t  fadingIn;   /* fading up to the position volume; Update leaves the volume alone meanwhile */
    uint8_t  pad[2];
};
}
#define AMBIENT_SLOTS      6

/* the sound id table (0x5F47A0 in the exe): samples first .. first + count - 1; SoundFx checks the id against SOUND_FX_COUNT */
static const resources::SoundFxEntry kSoundFx[SOUND_FX_COUNT] = {
    { 0x0, 0x1, 0x0 },
    { 0x1, 0x21, 0x0 },
    { 0x22, 0x1, 0x0 },
    { 0x23, 0x1, 0x0 },
    { 0x24, 0x8, 0x0 },
    { 0x2C, 0xA, 0x0 },
    { 0x36, 0x1, 0x0 },
    { 0x37, 0x1, 0x0 },
    { 0x38, 0x1, 0x0 },
    { 0x39, 0x1, 0x0 },
    { 0x3A, 0x1, 0x0 },
    { 0x3B, 0x1, 0x0 },
    { 0x3C, 0x7, 0x0 },
    { 0x43, 0x2, 0x0 },
    { 0x45, 0x1, 0x0 },
    { 0x46, 0x5, 0x0 },
    { 0x4B, 0x3, 0x0 },
    { 0x4E, 0x6, 0x0 },
    { 0x54, 0xC, 0x0 },
    { 0x60, 0xA, 0x0 },
    { 0x6A, 0x1, 0x0 },
    { 0x6B, 0x1, 0x0 },
    { 0x6C, 0x7, 0x0 },
    { 0x73, 0x5, 0x0 },
    { 0x78, 0x1, 0x0 },
    { 0x79, 0x1, 0x0 },
    { 0x7A, 0x2, 0x0 },
    { 0x7C, 0x4, 0x0 },
    { 0x80, 0x5, 0x0 },
    { 0x85, 0x2, 0x0 },
    { 0x87, 0x3, 0x0 },
    { 0x8A, 0x2, 0x0 },
    { 0x8C, 0x4, 0x0 },
    { 0x90, 0x3, 0x0 },
    { 0x93, 0x3, 0x0 },
    { 0x96, 0x8, 0x0 },
    { 0x9E, 0x1, 0x0 },
    { 0x9F, 0x3, 0x0 },
    { 0xA2, 0x3, 0x0 },
    { 0xA5, 0x2, 0x0 },
    { 0xA7, 0x4, 0x0 },
    { 0xAB, 0x19, 0x0 },
    { 0xC4, 0x2, 0x0 },
    { 0xC6, 0x1, 0x0 },
    { 0xC7, 0x1, 0x0 },
    { 0xC8, 0x3, 0x0 },
    { 0xCB, 0x8, 0x0 },
    { 0xD3, 0x3, 0x0 },
    { 0xD6, 0x3, 0x0 },
    { 0xD9, 0x2, 0x0 },
    { 0xDB, 0x2, 0x0 },
    { 0xDD, 0x5, 0x0 },
    { 0xE2, 0x2, 0x0 },
    { 0xE4, 0x1, 0x0 },
    { 0xE5, 0x5, 0x0 },
    { 0xEA, 0x1, 0x0 },
    { 0xEB, 0x1, 0x0 },
    { 0xEC, 0x1, 0x0 },
    { 0xED, 0x1, 0x0 },
    { 0xEE, 0x1, 0x0 },
    { 0xEF, 0x1, 0x0 },
    { 0xF0, 0x1, 0x0 },
    { 0xF1, 0x1, 0x0 },
    { 0xF2, 0x1, 0x0 },
    { 0xF3, 0x1, 0x0 },
    { 0xF4, 0x1, 0x0 },
    { 0xF5, 0x1, 0x0 },
    { 0xF6, 0x1, 0x0 },
    { 0xF7, 0x1, 0x0 },
    { 0xF8, 0x1, 0x0 },
    { 0xF9, 0x1, 0x0 },
    { 0xFA, 0x1, 0x0 },
    { 0xFB, 0x1, 0x0 },
    { 0xFC, 0x1, 0x0 },
    { 0xFD, 0x1, 0x0 },
    { 0xFE, 0x1, 0x0 },
    { 0xFF, 0x1, 0x0 },
    { 0x100, 0x1, 0x0 },
    { 0x101, 0x1, 0x0 },
    { 0x102, 0x1, 0x0 },
    { 0x103, 0x1, 0x0 },
    { 0x104, 0x1, 0x0 },
    { 0x105, 0x1, 0x0 },
    { 0x106, 0x1, 0x0 },
    { 0x107, 0x1, 0x0 },
    { 0x108, 0x1, 0x0 },
    { 0x109, 0x1, 0x0 },
    { 0x10A, 0x4, 0x0 },
    { 0x10E, 0x1, 0x0 },
    { 0x10F, 0x1, 0x0 },
    { 0x110, 0x1, 0x0 },
    { 0x111, 0x1, 0x0 },
    { 0x112, 0x1, 0x0 },
    { 0x113, 0x1, 0x0 },
    { 0x114, 0x1, 0x0 },
    { 0x115, 0x1, 0x0 },
    { 0x116, 0x6, 0x0 },
    { 0x11C, 0x1, 0x0 },
    { 0x11D, 0x1, 0x0 },
    { 0x11E, 0x1, 0x0 },
    { 0x11F, 0x1, 0x0 },
    { 0x120, 0x1, 0x0 },
    { 0x121, 0x3, 0x0 },
    { 0x124, 0x2, 0x0 },
    { 0x126, 0x1, 0x0 },
    { 0x127, 0x1, 0x0 },
    { 0x128, 0x3, 0x0 },
    { 0x12B, 0x1, 0x0 },
    { 0x12C, 0x1, 0x0 },
};
/* the six playlist names, indexed by the playlist (0x65D7A0 in the exe) */
static const char *const kPlaylistNames[6] = {
    "SETTLE",
    "FIGHT",
    "SEA",
    "DARK",
    "STARTMENU",
    "CREDITS",
};
/* the six ambient sounds of Update: the flag mask (0x65D7B8 in the exe) and the sound id (0x65D7D0) */
static const uint32_t kAmbientMask[AMBIENT_SLOTS] = {
    0x1,
    0x2,
    0x10,
    0x8,
    0x20,
    0x4,
};
static const unsigned kAmbientSound[AMBIENT_SLOTS] = {
    0x0,
    0x23,
    0x0,
    0x50,
    0x3D,
    0x24,
};
/* the six sounds of GUI events, see S4R_GuiSound (0x661980 in the exe) */
static const unsigned kGuiSounds[6] = {
    0x6,
    0x7,
    0xB,
    0xA,
    0x4C,
    0x4E,
};

/* object at *0x66063C: vfunc 8 (x, y) is false for map positions the sound manager has to keep silent
   (presumably the fog of war of the local player) */


// Origin (inferred): compiler-generated from ordinary C++: imul chain, fild, fmul by a float, _ftol in 0x4F35B0
// Float to int: _ftol truncation
/* (int)(v * k) as the original computes it: fild, fmul with a float constant, _ftol */
static int MulFtol(int v, const float *k)
{
    int r;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[k]\n\t"
                     "calll  *%[ftol]\n\t"
                     : "=&a"(r)
                     : [v] "m"(v), [k] "m"(*k), [ftol] "m"(kFtol)
                     : "edx", "ecx", "st", "memory");
    return r;
}

/* the name of each sound id (0x5F23B4 in the exe: name and id pairs, of which only the names are read) */
static const char *const kSoundNames[SOUND_FX_COUNT] = {
    "SOUND_NO_SOUND",
    "SOUND_AMB_BIRD",
    "SOUND_AMB_CRUSHBIGHOUSE",
    "SOUND_AMB_CRUSHSMALLHOUSE",
    "SOUND_BUILD_DIG",
    "SOUND_BUILD_HAMMER",
    "SOUND_GUI_BUILDBUTTONDOWN",
    "SOUND_GUI_BUILDBUTTONUP",
    "SOUND_GUI_MAINBUTTONDOWN",
    "SOUND_GUI_MAINBUTTONUP",
    "SOUND_GUI_SUBBUTTONDOWN",
    "SOUND_GUI_SUBBUTTONUP",
    "SOUND_WORK_AXE",
    "SOUND_WORK_PICKAXE",
    "SOUND_WORK_PLANT",
    "SOUND_WORK_FARMERSEED",
    "SOUND_WORK_FARMERHARVEST",
    "SOUND_WORK_GETWATER",
    "SOUND_FIGHT_SWORD",
    "SOUND_FIGHT_BOW",
    "SOUND_WORK_MILLDRIVE",
    "SOUND_WORK_MELT_DOOR",
    "SOUND_WORK_MELT",
    "SOUND_WORK_SAWMILL",
    "SOUND_WORK_HEAL",
    "SOUND_ANIMAL_SEAGUL",
    "SOUND_ANIMAL_BEAR",
    "SOUND_ANIMAL_BUG",
    "SOUND_ANIMAL_FISH",
    "SOUND_ANIMAL_DOLPHIN",
    "SOUND_ANIMAL_DUG",
    "SOUND_ANIMAL_DONKEY",
    "SOUND_ANIMAL_JAGUAR",
    "SOUND_ANIMAL_SHEEP",
    "SOUND_ANIMAL_PIG",
    "SOUND_AMB_OCEAN",
    "SOUND_AMB_RIVER",
    "SOUND_WORK_GEOLOGIST",
    "SOUND_WORK_GEOLOGIST_FOUND",
    "SOUND_WORK_SMITH_HAMMER",
    "SOUND_WORK_SMITH_COOL",
    "SOUND_FIGHT_DIE",
    "SOUND_WORK_LOOKOUTTOWER",
    "SOUND_WORK_FISHER_RODOUT",
    "SOUND_WORK_FISHER_RODIN",
    "SOUND_WORK_FISHER_CATCH",
    "SOUND_IDLE_SNIFF",
    "SOUND_AMB_RAIN",
    "SOUND_AMB_FIRE",
    "SOUND_FIGHT_FIREBALL",
    "SOUND_WORK_MINER",
    "SOUND_AMB_THUNDER",
    "SOUND_MISC_BELL",
    "SOUND_AMB_BEES",
    "SOUND_MISC_HEAL",
    "SOUND_MAGIC_MAGIC01",
    "SOUND_MAGIC_MAGIC02",
    "SOUND_MAGIC_MAGIC03",
    "SOUND_MAGIC_MAGIC04",
    "SOUND_MAGIC_MAGIC05",
    "SOUND_MAGIC_FRIGHTENSOLDIERS",
    "SOUND_AMB_WIND",
    "SOUND_MAGIC_THORSHAMMER",
    "SOUND_MAGIC_TELEPORT",
    "SOUND_MAGIC_SMELTSNOW",
    "SOUND_MAGIC_GIFTOFGOD",
    "SOUND_MAGIC_FERTILITY",
    "SOUND_MAGIC_CHANGEGOOD",
    "SOUND_MAGIC_BARBARIAN",
    "SOUND_ANIMAL_BURN",
    "SOUND_MAGIC_BLOODRUSH",
    "SOUND_MAGIC_STONECURSE",
    "SOUND_MAGIC_DEFENSESHIELD",
    "SOUND_MAGIC_INCREASEANIMALS",
    "SOUND_MAGIC_FOODFISH",
    "SOUND_MAGIC_JUPITERS_LIGTHNING",
    "SOUND_GUI_BELL01",
    "SOUND_GUI_BELL02",
    "SOUND_GUI_HEAL01",
    "SOUND_GUI_HEAL02",
    "SOUND_AMB_DESERT",
    "SOUND_MAGIC_RAISERANK",
    "SOUND_MAGIC_FREEZESOLDIERS",
    "SOUND_MAGIC_REFRESHRESOURCES",
    "SOUND_MAGIC_PUNISHSOLDIERS",
    "SOUND_AMB_IMPACTTARGET",
    "SOUND_AMB_IMPACTWATER",
    "SOUND_IDLE_NEWSPAPER",
    "SOUND_CRUSH_SMALLBUILDING",
    "SOUND_CRUSH_BIGBUILDING",
    "SOUND_AMB_ATTACKBIGBUILDING",
    "SOUND_AMB_ATTACKSMALLBUILDING",
    "SOUND_AMB_WATERHITATARGET",
    "SOUND_MAGIC_SLAVE",
    "SOUND_GUI_CLICK01",
    "SOUND_GUI_CLICK02",
    "SOUND_WORK_TREEFALL",
    "SOUND_MAGIC_DARKDRY",
    "SOUND_MAGIC_MAGICDOOR",
    "SOUND_MAGIC_MANAKOPTERTURN",
    "SOUND_MAGIC_MANAKOPTERROTOR",
    "SOUND_EFFECTS_MANAKOPTEREXPLODE",
    "SOUND_FIGHT_BACKPACKCATAPULTIST",
    "SOUND_FIGHT_WARMACHINEBALLIST",
    "SOUND_EFFECTS_EXPLOSIONAMMOMAKER",
    "SOUND_AMB_HORN",
    "SOUND_AMB_SNORE",
    "SOUND_WORK_SUNFLOWER",
    "SOUND_AMB_MAGICSTONES",
};
/* 0x4F31E0: name of a sound id */
static const char *SoundName(unsigned id) { return id < SOUND_FX_COUNT ? kSoundNames[id] : "<INVALID>"; }

/* s += text, through a temporary (the original appends in place; the result is the same) */
static void StrAppend(MsvcString *s, const char *text)
{
    MsvcString tmp;
    MSVCP60_Concat(&tmp, s, text);
    s->Assign(tmp);
    tmp.Free();
}

/* ------------------------------------------------------------------------ */
/* creation                                                                  */
/* ------------------------------------------------------------------------ */

/* 0x4EC7B0 */
bool CC_CDECL S4R_InitSoundEngine()
{
    if (GetSoundInterfaceVersion() != SOUND_INTERFACE_VERSION) {
        util::ShowMessage(util::SAppGlobals::MainWindow(), "Wrong version of sound engine!", "Error:", MB_ICONWARNING);
        S4R_Trace("Wrong version of sound engine!");
    } else {
        void         *mem    = game_new(4);
        ISoundEngine *engine = NULL;
        if (mem) {
            ISoundEngine_ctor(mem);
            *(const void **)mem = VTBL_SoundEngine;
            engine              = (ISoundEngine *)mem;
        }
        engine::ISoundEngine::Current() = engine;
        if (engine) {
            if (engine->Init(engine::IGuiEngine::EmptyText(), 22050, true, 16, 28, 4)) {
                S4R_Trace(engine->VCStart(engine::IEventEngine::Current(), 1) ? "INIT VOICE-CHAT COMPLETE" : "INIT VOICE-CHAT FAILED");
                engine::ISoundEngine::Current()->SetTimerInterval(0x47);
            } else {
                if (engine::ISoundEngine::Current())
                    CppDeleteObject(engine::ISoundEngine::Current(), 0);
                engine::ISoundEngine::Current() = NULL;
            }
        }
    }
    S4R_Log("sound engine %s", engine::ISoundEngine::Current() ? "created" : "NOT created");
    return engine::ISoundEngine::Current() != NULL;
}

/* 0x4ECB50 */
bool CC_CDECL S4R_InitSoundManager()
{
    void *mem = util::Alloc<CSoundManager>();
    resources::CSoundManager::Current()  = mem ? new (mem) CSoundManager : NULL;
    /* bug of the original kept: no test for NULL (a failed allocation crashes here) */
    bool ok = resources::CSoundManager::Current()->OpenSoundFiles();
    S4R_Log("sound manager: %u samples, sound files %s", resources::CSoundManager::Current()->m_sampleCount, ok ? "open" : "NOT open");
    return ok;
}

/* 0x4F3380 */
CSoundManager::CSoundManager()
{
    m_str.allocator = 0;
    m_str.ptr       = NULL;
    m_str.len       = 0;
    m_str.res       = 0;
    m_soundLevel = m_musicLevel = 100;
    m_masterVolume = m_soundVolume = m_musicVolume = 100;
    m_pan     = 0x40;
    m_race    = -2;
    m_silData = NULL;
    m_sndFile = NULL;
    m_sndData = NULL;
    m_samples       = NULL;
    m_sampleVolumes = NULL;
    /* m_sampleCount is left for OpenSoundFiles, as in the original */
    for (int i = 0; i < 101; i++) /* fild/fmul/fstp: the product is exact before the rounding to float */
        m_levels[i] = (float)((double)i * (double)kPercent);
}

/* 0x4F3410 */
CSoundManager::~CSoundManager()
{
    if (engine::ISoundEngine::Current())
        engine::ISoundEngine::Current()->StopPlayback();
    if (m_sndFile) {
        void *base = FileEx_Base(m_sndFile); /* IFileEx::Close (virtual, slot 8) */
        ((void (CC_THISCALL *)(void *, const char *, int))VFUNC(base, 8))(base, FILEEX_H, 0x92);
        util::Free(m_silData);
        m_silData = NULL;
        CppDeleteObject(m_sndFile, 6);
        m_sndFile = NULL;
    }
    if (m_samples)
        util::Free(m_samples);
    if (m_sampleVolumes)
        util::Free(m_sampleVolumes);
    m_str.Free(); /* the original erases the string first; the result is the same */
}

/* open(); in catch (CBBFileException&) emulation: false when it threw */
static bool __attribute__((noinline)) TryFileExOpen(void *base, const char *path, int mode, int a, const char *src,
                                                    int line, bool isVirtual)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        if (isVirtual) /* IFileEx::Open, slot 0 */
            ((void (CC_THISCALL *)(void *, const char *, int, int, const char *, int))VFUNC(base, 0))(base, path, mode,
                                                                                                    a, src, line);
        else
            S4R_CFileEx_OpenC(base, path, mode, a, src, line);
        CatchType_End(frame);
        return true;
    }
    return false;
}

/* 0x4F4690: snd\0.sil holds the offset of each sample in snd\0.snd, which stays open (its data mapped) */
bool CSoundManager::OpenSoundFiles()
{
    CFileEx sil;
    FileEx_Construct(&sil);
    if (!TryFileExOpen(FileEx_Base(&sil), "snd\\0.sil", 6, 0, SOUNDMANAGER_CPP, 0x391, false)) {
        S4R_Trace("CSoundManager::OpenSoundFiles : Couldn't open file snd\\0.sil");
        FileEx_Destruct(&sil);
        return false;
    }
    unsigned size = S4R_CFileEx_GetSize(&sil);
    m_sampleCount = (size - 0x14) >> 2;
    if (m_sampleCount != (unsigned)(CSoundManager::ExpectedSamples1() + CSoundManager::ExpectedSamples2()))
        S4R_Trace("CSoundManager::OpenSoundFiles : Number of items differs read %d expected %d", m_sampleCount,
                  CSoundManager::ExpectedSamples1() + CSoundManager::ExpectedSamples2());
    /* bug of the original kept: `size` bytes are read into a buffer of size & ~3 */
    m_silData = util::NewBytes<uint32_t>(size & ~3u);
    S4R_CFileEx_Read(FileEx_Base(&sil), m_silData, 1, size, SOUNDMANAGER_CPP, 0x3A9);

    /* new CFileEx (inlined constructor; the CFile part is out of line here) */
    CFileEx *snd = util::Alloc<CFileEx>();
    if (snd) {
        snd->vbptr     = VBTBL_CFileEx;
        snd->vbaseVptr = VTBL_IFileEx;
        S4R_CFile_ctor(&snd->file);
        snd->file.vptr = VTBL_CFileEx;
        int vbaseOffset = snd->vbptr[1];
        *(const void **)((char *)&snd->vbptr + vbaseOffset) = VTBL_CFileEx_IFileEx;
        *(int *)((char *)&snd->vbptr + vbaseOffset - 4)     = vbaseOffset - 0x20;
        snd->file.isTextMode = 1;
        snd->mappingHandle = 0;
        snd->mappedView    = 0;
        snd->isFromArchive = 0;
        snd->isMapped      = 0;
        snd->file.msvcFile = 0;
        snd->fileSize      = 0;
        snd->mapPosition   = 0;
    }
    m_sndFile = snd; /* bug of the original kept: used without a NULL test */
    if (!TryFileExOpen(FileEx_Base(snd), "snd\\0.snd", 6, 1, SOUNDMANAGER_CPP, 0x3B6, true)) {
        S4R_Trace("CSoundManager::OpenSoundFiles : Couldn't open file snd\\0.snd");
        FileEx_Destruct(&sil);
        return false;
    }
    m_samples       = util::NewArray<SoundSample *>(m_sampleCount);
    m_sampleVolumes = util::NewArray<int>(m_sampleCount);
    void *base      = FileEx_Base(snd); /* IFileEx slot 3: the file's data */
    m_sndData       = ((uint8_t * (CC_THISCALL *)(void *))VFUNC(base, 3))(base);
    for (unsigned i = 0; i < m_sampleCount; i++) {
        uint32_t offset = m_silData[5 + i];
        m_samples[i]    = offset ? (SoundSample *)(m_sndData + (offset & ~3u)) : NULL;
        /* quirk of the original kept: the volumes are read per sample, with the name of the sound id
           of the same number ("<INVALID>" from sample 0x6D on), and PlaySoundFX indexes them by sound id */
        m_sampleVolumes[i] = config::CConfigManager::Current()->GetInt("SOUND_VOLUMES", SoundName(i), 100);
    }
    FileEx_Destruct(&sil);
    return true;
}

/* ------------------------------------------------------------------------ */
/* sound effects                                                             */
/* ------------------------------------------------------------------------ */

/* 0x4F35B0: master * a * b * c / 1e6 (four factors of 0..100), clamped to the engine's 0..127 */
int CSoundManager::CalcVolume(int a, int b, int c)
{
    int product = (int)((unsigned)m_masterVolume * (unsigned)a * (unsigned)b * (unsigned)c);
    int scaled = MulFtol(product, &kVolumeScale);
    if (scaled > 0x7F)
        return 0x7F;
    return scaled < 0 ? 0 : scaled;
}

// Origin (inferred): compiler-generated from ordinary C++: fild/fmul/fadd with _ftol in 0x4F4B20
// Float to int: _ftol truncation
/* 0x4F4B20: volume (0..127) and pan (0 left .. 127 right) of a sound at map position x, y */
void CSoundManager::CalcPosition(int x, int y, int *volume, int *pan)
{
    if (!game::map::CFogging::Current()->CallIsCellVisible(x, y)) {
        *volume = 0;
        *pan    = 0x7F;
        return;
    }
    int sx, sy;
    engine::IGfxEngine::GetScreenOffsetsByMapIndices(x, y, sx, sy);
    if (sx < 0 || sy < 0) {
        *volume = 0;
        *pan    = 0x7F;
        return;
    }
    int outputWidth  = engine::IGfxEngine::Current()->GetOutputWidth();
    int outputHeight = engine::IGfxEngine::Current()->GetOutputHeight();
    int dx = (outputWidth >> 1) - sx, dy = (outputHeight >> 1) - sy;
    /* 100 at the screen centre, 0 at the corners */
    *volume = 100 - (dy * dy + dx * dx) * 100 / ((outputHeight * outputHeight + outputWidth * outputWidth) >> 2);
    /* scaled with the zoom: (int)(zoom + 20) */
    const double zoomScale = game::states::game::CStateGame::Current()->ZoomScale();
    int zoom;
    __asm__ volatile("fldl   %[z]\n\t"
                     "fadds  %[k]\n\t"
                     "calll  *%[ftol]\n\t"
                     : "=&a"(zoom)
                     : [z] "m"(zoomScale), [k] "m"(kZoomBase), [ftol] "m"(kFtol)
                     : "edx", "ecx", "st", "memory");
    *volume = MulFtol(*volume * zoom, &kPercent);
    *pan    = sx * 127 / outputWidth;
    /* quirk of the original kept: the sound volume is applied twice here (and once more in PlaySoundFX) */
    *volume = CalcVolume(m_soundVolume, *volume, m_soundVolume);
}

/* 0x4F3680: play a random sample of sound `id`; returns the engine's handle, 0 if none */
unsigned CSoundManager::PlaySoundFX(unsigned id, int volume, int pan, int a, int loop)
{
    if (id == 0)
        return 0;
    if (id >= SOUND_FX_COUNT) {
        if (BBSupportDbgReportF(1, SOUNDMANAGER_CPP, 0x115, "CSoundManager::PlaySoundFX(): Invalid sound id %i!", id) == 1)
            __builtin_debugtrap();
        return 0;
    }
    if (!engine::ISoundEngine::Current())
        return 0;
    const SoundFxEntry &fx  = kSoundFx[id];
    unsigned            idx = (unsigned)crt_rand() % fx.count + fx.first;
    if (idx > m_sampleCount) /* bug of the original kept: > instead of >=, idx == count reads past the table */
        return 0;
    SoundSample *sample = m_samples[idx];
    if (!sample) {
        S4R_Trace("CSoundManager::PlaySoundFX : Sound %s isn't mapped.", SoundName(id));
        return 0;
    }
    int level = CalcVolume(m_soundVolume, m_sampleVolumes[id], volume);
    if (sample->type == 1)
        return engine::ISoundEngine::Current()->PlaySoundFromMemory(sample->data, ".wav", sample->size, level, pan, a, loop);
    S4R_Trace("CSoundManager::PlaySoundFX : Sound %s has unknown Type %d.", SoundName(id), sample->type);
    return 0;
}

/* 0x4F35F0: a sound at a map position */
unsigned CSoundManager::PlaySoundFXAt(unsigned id, int x, int y, int loop)
{
    if (id == 0)
        return 0;
    int volume, pan;
    CalcPosition(x, y, &volume, &pan);
    return PlaySoundFX(id, volume, pan, 100, loop);
}

/* 0x4F3640: a sound of the user interface, full volume, centred */
unsigned CSoundManager::PlayGuiSound(unsigned id)
{
    if (id == 0)
        return 0;
    return PlaySoundFX(id, 100, m_pan, 100, 0);
}

/* 0x5723D0: GUI event sounds, 0 = pointer leaves a control, 1 = enters, 2 = click, 3..5 others */
void CC_CDECL S4R_GuiSound(int which)
{
    if (which >= 0 && which < 6)
        resources::CSoundManager::Current()->PlayGuiSound(kGuiSounds[which]);
}

/* 0x4F37A0: a speech file (mission briefings) */
unsigned CSoundManager::PlaySpeech(const char *file, int volume, int a)
{
    if (!engine::ISoundEngine::Current())
        return 0;
    return engine::ISoundEngine::Current()->PlaySoundFile(file, volume, a);
}

/* 0x4F4470: stop the ambient sounds and all playback (speech) */
void CSoundManager::StopSounds()
{
    if (!engine::ISoundEngine::Current())
        return;
    for (int i = 0; i < AMBIENT_SLOTS; i++)
        if (engine::ISoundEngine::Current()->IsRunning(AmbientSlots()[i].handle))
            engine::ISoundEngine::Current()->StopSample(AmbientSlots()[i].handle);
    engine::ISoundEngine::Current()->StopPlayback();
}

/* 0x4F44D0 */
void CSoundManager::StopSample(unsigned h)
{
    if (engine::ISoundEngine::Current())
        engine::ISoundEngine::Current()->StopSample(h);
}

/* 0x4F4B00: true without a sound engine */
bool CSoundManager::IsRunning(unsigned h)
{
    if (!engine::ISoundEngine::Current())
        return true;
    return engine::ISoundEngine::Current()->IsRunning(h);
}

/* 0x4F37D0 / 0x4F3840: volumes 0..100 */
void CSoundManager::SetMusicVolume(int v)
{
    if (!engine::ISoundEngine::Current())
        return;
    m_musicVolume = v;
    m_musicLevel  = m_masterVolume * v / 100;
    if (m_musicLevel > 0x7F)
        m_musicLevel = 0x7F;
    else if (m_musicLevel < 0)
        m_musicLevel = 0;
    engine::ISoundEngine::Current()->ChangeStreamVolume(m_musicLevel);
}

void CSoundManager::SetSoundVolume(int v)
{
    if (!engine::ISoundEngine::Current())
        return;
    m_soundVolume = v;
    m_soundLevel  = m_masterVolume * v / 100;
    if (m_soundLevel > 0x7F)
        m_soundLevel = 0x7F;
    else if (m_soundLevel < 0)
        m_soundLevel = 0;
    engine::ISoundEngine::Current()->ChangeSoundVolume(m_soundLevel);
}

/* ------------------------------------------------------------------------ */
/* music                                                                     */
/* ------------------------------------------------------------------------ */

/* 0x4F4450 */
void CSoundManager::StopMusic()
{
    if (engine::ISoundEngine::Current())
        engine::ISoundEngine::Current()->StopStreams();
    m_race = -2;
}

/* 0x4F43D0: the playlists of `race` (0..5; < 0 all) and start playlist `start`; with a negative race
   and a folder, every mp3 file of the folder in one playlist. Nothing happens while `race` is loaded. */
unsigned CSoundManager::PlayMusic(int race, int start, const char *dir)
{
    if (!engine::ISoundEngine::Current())
        return 0;
    if (m_race == race)
        return CSoundManager::MusicHandle();
    if (dir && race < 0) {
        if (!LoadDirPlaylist(dir))
            return 0;
        start = 0;
    } else if (!LoadPlaylists(race, dir)) {
        return 0;
    }
    m_race        = race;
    CSoundManager::MusicHandle() = engine::ISoundEngine::Current()->StartPlaylist(start, m_musicLevel);
    return CSoundManager::MusicHandle();
}

/* 0x4F38B0 */
unsigned CSoundManager::PlayMusicDir(const char *dir) { return PlayMusic(-1, 0, dir); }

/* 0x4F44F0: switch to another of the loaded playlists (CLogic: 0 settle, 1 fight, 3 dark land) */
unsigned CSoundManager::ChangePlaylist(int list)
{
    if (!engine::ISoundEngine::Current())
        return 0;
    return engine::ISoundEngine::Current()->ChangePlaylist(list, m_musicLevel);
}

/* 0x4F38D0: one playlist with every "*.mp3" of a folder, 2.5 s cross-fade */
bool CSoundManager::LoadDirPlaylist(const char *dir)
{
    if (!engine::ISoundEngine::Current())
        return false;
    m_race = -1;
    StopMusic(); /* sets it to -2 again; PlayMusic sets it afterwards */
    engine::ISoundEngine::Current()->CreatePlaylists(1);
    engine::ISoundEngine::Current()->InitPlaylist(0, 0);
    MsvcString title, folder;
    title.InitEmpty();
    folder.InitEmpty();
    folder.Assign(dir);
    /* bug of the original kept: a folder name of 254 characters or more overflows the pattern buffer;
       an empty one reads dir[-1] */
    char pattern[260];
    strcpy(pattern, dir);
    if (dir[strlen(dir) - 1] == '\\') {
        strcat(pattern, "*.mp3");
    } else {
        strcat(pattern, "\\*.mp3");
        StrAppend(&folder, "\\");
    }
    WIN32_FIND_DATAA found;
    HANDLE           find = FindFirstFileA(pattern, &found);
    if (find == INVALID_HANDLE_VALUE) {
        folder.Free();
        title.Free();
        return false;
    }
    do {
        title.Assign(folder);
        StrAppend(&title, found.cFileName);
        engine::ISoundEngine::Current()->AddTitleToPlaylist(0, &title, 2500);
    } while (FindNextFileA(find, &found));
    FindClose(find);
    folder.Free();
    title.Free();
    return true;
}

/* 0x4F3C10 */
bool CSoundManager::LoadPlaylists(int race, const char *dir)
{
    if (!engine::ISoundEngine::Current())
        return false;
    StopMusic();
    engine::ISoundEngine::Current()->CreatePlaylists(6);
    if (race < 0) {
        for (int i = 0; i < 6; i++)
            LoadRacePlaylists(i, dir);
    } else {
        LoadRacePlaylists(race, dir);
        LoadRacePlaylists(5, dir); /* the menu's playlists (STARTMENU, CREDITS) */
    }
    return true;
}

/* the file test of 0x4F3C80: try { CFile.Open(name, 6); CFile.Close(); } catch (CBBFileException&) */
static bool __attribute__((noinline)) TryOpenClose(CFile *f, MsvcString *name)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        S4R_CFile_Open(f, name, 6, FILE_H, 0);
        S4R_CFile_Close(f, FILE_H, 0);
        CatchType_End(frame);
        return true;
    }
    return false;
}

/* 0x4F3C80: for each of the six playlists the config section <RACE>SOUNDTRACKS_<LIST> lists the files
   (keys <RACE>0, <RACE>1, ...) and <RACE>SOUNDTRACKS_<LIST>_FADETIME their fade times. A file that
   cannot be opened is looked for in `dir` as well. */
bool CSoundManager::LoadRacePlaylists(int race, const char *dir)
{
    static const char *const kRace[6] = {"ROMAN", "VIKING", "MAYA", "DARK", "TROJAN", "MENU"};
    if ((unsigned)race > 5)
        return false;
    MsvcString raceName, empty, key, sectionBase, section, fadeSection, file, tmp, tmp2;
    raceName.Init(kRace[race]);
    empty.Init(engine::IGuiEngine::EmptyText());
    key.InitEmpty();
    sectionBase.InitEmpty();
    section.InitEmpty();
    fadeSection.InitEmpty();
    file.InitEmpty();
    MSVCP60_Concat(&tmp, &raceName, "SOUNDTRACKS");
    sectionBase.Assign(tmp);
    tmp.Free();
    for (int list = 0; list < 6; list++) {
        MSVCP60_Concat(&tmp2, &sectionBase, "_");
        MSVCP60_Concat(&tmp, &tmp2, kPlaylistNames[list]);
        section.Assign(tmp);
        tmp.Free();
        tmp2.Free();
        MSVCP60_Concat(&tmp, &section, "_FADETIME");
        fadeSection.Assign(tmp);
        tmp.Free();
        int count = config::CConfigManager::Current()->GetKeyCount(section.CStr());
        if (count <= 0)
            continue;
        engine::ISoundEngine::Current()->InitPlaylist(list, 0);
        for (int i = 0; i < count; i++) {
            char num[12];
            crt_sprintf(num, "%d", i);
            MSVCP60_Concat(&tmp, &raceName, num);
            key.Assign(tmp);
            tmp.Free();
            config::CConfigManager::Current()->GetString(&tmp, section.CStr(), key.CStr(), &empty);
            file.Assign(tmp);
            tmp.Free();
            if (!MSVCP60_NeCStr(&file, engine::IGuiEngine::EmptyText()))
                continue;

            /* CFile f; (inlined constructor) */
            CFile f;
            f.vptr = VTBL_IFile_base;
            f.name.Init("test");
            f.delimiters.InitEmpty();
            f.msvcFile = 0;
            f.vptr    = VTBL_CFile;
            f.isTextMode = 1;
            f.delimiters.Assign(" /\n\r\t", 5);

            bool ok = TryOpenClose(&f, &file);
            if (!ok && dir) {
                /* bug of the original kept: 256-byte buffer, no length check */
                char path[0x100];
                crt_sprintf(path, "%s\\%s", dir, file.CStr());
                file.Assign(path);
                ok = TryOpenClose(&f, &file);
            }
            if (ok)
                engine::ISoundEngine::Current()->AddTitleToPlaylist(list, &file, config::CConfigManager::Current()->GetInt(fadeSection.CStr(), key.CStr(), 0));

            /* ~CFile() */
            f.vptr = VTBL_CFile;
            S4R_CFile_Close(&f, FILE_H, 0);
            f.delimiters.Free();
            f.name.Free();
            f.vptr = VTBL_IFile_base;
        }
    }
    file.Free();
    fadeSection.Free();
    section.Free();
    sectionBase.Free();
    key.Free();
    empty.Free();
    raceName.Free();
    return true;
}

/* ------------------------------------------------------------------------ */
/* 0x4F4C60 - Update: ambient sounds, once per game tick (CGameRun::Run)      */
/* ------------------------------------------------------------------------ */

void CSoundManager::Update()
{
    if (!engine::ISoundEngine::Current())
        return;
    int mapX, mapY;
    int outputHeight = engine::IGfxEngine::Current()->GetOutputHeight();
    int outputWidth = engine::IGfxEngine::Current()->GetOutputWidth();
    engine::IGfxEngine::Current()->GetClosestMapPoint(outputWidth >> 1, outputHeight >> 1, mapX, mapY);
    const game::map::MapSector *sector = game::map::MapSector::At(static_cast<uint32_t>(mapX >> 4), static_cast<uint32_t>(mapY >> 4));
    int            volume, pan;
    CalcPosition(mapX, mapY, &volume, &pan);
    if (volume < 5)
        volume = 0;
    for (int i = 0; i < AMBIENT_SLOTS; i++) {
        AmbientSlot &slot = AmbientSlots()[i];
        if (sector->flags & (uint8_t)kAmbientMask[i]) {
            if (!engine::ISoundEngine::Current()->IsRunning(slot.handle)) {
                /* start silent and fade in over 0.5 s */
                unsigned handle = PlaySoundFX(kAmbientSound[i], 0, pan, 100, 1);
                if ((int)handle > 0) {
                    slot.handle = handle;
                    engine::ISoundEngine::Current()->Fade(handle, volume, 500);
                    slot.fadingIn  = 1;
                    slot.fadingOut = 0;
                } else {
                    slot.handle    = 0xFFFFFFFF;
                    slot.fadingOut = 0;
                }
            } else {
                if (volume <= engine::ISoundEngine::Current()->GetVolume(slot.handle))
                    slot.fadingIn = 0;
                if (!slot.fadingIn) {
                    engine::ISoundEngine::Current()->ChangePan(slot.handle, pan);
                    engine::ISoundEngine::Current()->ChangeVolume(slot.handle, volume);
                }
                slot.fadingOut = 0;
            }
        } else if (engine::ISoundEngine::Current()->IsRunning(slot.handle) && !slot.fadingOut) {
            engine::ISoundEngine::Current()->Fade(slot.handle, 0, 500);
            slot.fadingOut = 1;
            slot.fadingIn  = 0;
        }
        if (!engine::ISoundEngine::Current()->IsRunning(slot.handle)) {
            engine::ISoundEngine::Current()->StopSample(slot.handle);
            slot.fadingOut = 0;
            slot.fadingIn  = 0;
            slot.handle    = 0xFFFFFFFF;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* hook entry points on the original members                                 */
/* ------------------------------------------------------------------------ */

CSoundManager *CC_THISCALL S4R_CSoundManager_ctor(CSoundManager *self) { return new (self) CSoundManager; }
void CC_THISCALL S4R_CSoundManager_dtor(CSoundManager *self) { self->~CSoundManager(); }
bool CC_THISCALL S4R_CSoundManager_OpenSoundFiles(CSoundManager *self) { return self->OpenSoundFiles(); }
int CC_THISCALL S4R_CSoundManager_CalcVolume(CSoundManager *self, int a, int b, int c) { return self->CalcVolume(a, b, c); }
void CC_THISCALL S4R_CSoundManager_CalcPosition(CSoundManager *self, int x, int y, int *volume, int *pan)
{
    self->CalcPosition(x, y, volume, pan);
}
unsigned CC_THISCALL S4R_CSoundManager_PlaySoundFX(CSoundManager *self, unsigned id, int volume, int pan, int a, int loop)
{
    return self->PlaySoundFX(id, volume, pan, a, loop);
}
unsigned CC_THISCALL S4R_CSoundManager_PlaySoundFXAt(CSoundManager *self, unsigned id, int x, int y, int loop)
{
    return self->PlaySoundFXAt(id, x, y, loop);
}
unsigned CC_THISCALL S4R_CSoundManager_PlayGuiSound(CSoundManager *self, unsigned id) { return self->PlayGuiSound(id); }
unsigned CC_THISCALL S4R_CSoundManager_PlaySpeech(CSoundManager *self, const char *file, int volume, int a)
{
    return self->PlaySpeech(file, volume, a);
}
void CC_THISCALL S4R_CSoundManager_SetMusicVolume(CSoundManager *self, int v) { self->SetMusicVolume(v); }
void CC_THISCALL S4R_CSoundManager_SetSoundVolume(CSoundManager *self, int v) { self->SetSoundVolume(v); }
unsigned CC_THISCALL S4R_CSoundManager_PlayMusic(CSoundManager *self, int race, int start, const char *dir)
{
    return self->PlayMusic(race, start, dir);
}
unsigned CC_THISCALL S4R_CSoundManager_PlayMusicDir(CSoundManager *self, const char *dir) { return self->PlayMusicDir(dir); }
void CC_THISCALL S4R_CSoundManager_StopMusic(CSoundManager *self) { self->StopMusic(); }
void CC_THISCALL S4R_CSoundManager_StopSounds(CSoundManager *self) { self->StopSounds(); }
void CC_THISCALL S4R_CSoundManager_StopSample(CSoundManager *self, unsigned h) { self->StopSample(h); }
bool CC_THISCALL S4R_CSoundManager_IsRunning(CSoundManager *self, unsigned h) { return self->IsRunning(h); }
unsigned CC_THISCALL S4R_CSoundManager_ChangePlaylist(CSoundManager *self, int list) { return self->ChangePlaylist(list); }
void CC_THISCALL S4R_CSoundManager_Update(CSoundManager *self) { self->Update(); }
bool CC_THISCALL S4R_CSoundManager_LoadDirPlaylist(CSoundManager *self, const char *dir) { return self->LoadDirPlaylist(dir); }
bool CC_THISCALL S4R_CSoundManager_LoadPlaylists(CSoundManager *self, int race, const char *dir)
{
    return self->LoadPlaylists(race, dir);
}
bool CC_THISCALL S4R_CSoundManager_LoadRacePlaylists(CSoundManager *self, int race, const char *dir)
{
    return self->LoadRacePlaylists(race, dir);
}

/* 0x4F31E0 (cdecl; one stack argument; plain ret): the name of a sound id, "<INVALID>" for ids past the table */
const char *CC_CDECL S4R_CSoundManager_SoundName(unsigned id)
{
    const char *name = SoundName(id);
    S4R_NO_TAIL_JUMP();
    return name;
}
