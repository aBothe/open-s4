/**
 * @file CStateGame_Options.cpp
 * @brief CStateGame: the in-game options (`SGameOptions` at +0xE4, `SPlayerOption`)
 * @details
 *   FillOptions (0x4C66F0), ApplyOptions (0x4C6CE0), ApplySoundOptions (0x4C7230), CheatCommand (0x4C70D0, "!win").
 *   The GUI controller's Refresh (0x561430) stays original. Run at every game start: seed traces identical, and the end
 *   statistic screen works after them. The options panels themselves were not opened.
 */

/*
 * CStateGame_Options.cpp - CStateGame: the in-game options (graphics, sound, messages, scrolling)
 *
 * FillOptions copies the settings of GAMESETTINGS.cfg (the config variables, globals at 0x7B8xxx) and the
 * players into the options panels' data (CStateGame + 0xE4); ApplyOptions writes the panels' values back
 * and saves the file after nearly every one; ApplySoundOptions puts the sound settings into effect.
 */
#include "game/PlayerTable.hpp"
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "io/CFileSystem.hpp"
#include "engine/ISoundEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameType.hpp"
#include "game/states/CStateGame.hpp"
#include "game/CEndStatistic.hpp"
#include "game/states/SPlayerOption.hpp"
#include "game/states/SGameOptions.hpp"

using engine::CEvn_Event;
using ::game::CGameType;
using ::game::states::game::CStateGame;
using msvc6::MsvcString;
using msvc6::MsvcWString;
using ::game::states::game::SGameOptions;
using ::game::states::game::SPlayerOption;

#define g_numPlayers  GAME_VAR(int, 0x007D207C)
#define g_playerTeam(p) GAME_VAR(int, 0x008076DC + 4 * (p))
#define g_pGameType   GAME_VAR(char *, 0x00A326C0)
#define g_guiController GAME_VAR(void *, 0x00A32A30)
#define FUN_00561430_GuiController_Refresh ((void (CC_THISCALL *)(void *, bool))0x00561430)

/* config variables of GAMESETTINGS (the values' addresses; see config/configvars.inc) */
#define cfg_Screenmode         GAME_VAR(int, 0x007B8D88)
#define cfg_LandscapeHardware  GAME_VAR(int, 0x007B8D28)
#define cfg_ObjectHardware     GAME_VAR(int, 0x007B8DB8)
#define cfg_TextureQuality     GAME_VAR(int, 0x007B8B80)
#define cfg_Filtering          GAME_VAR(int, 0x007B8E68)
#define cfg_MsgHistory         GAME_VAR(int, 0x007B8CE8)
#define cfg_MsgLevelMask       GAME_VAR(int, 0x007B8C90)
#define cfg_SoundFXEnabled     g_cfgSound2On
#define cfg_SoundFXVolume      g_cfgSound2Volume
#define cfg_MusicEnabled       g_cfgMusicOn
#define cfg_MusicVolume        g_cfgMusicVolume
#define cfg_VoiceChatEnabled   GAME_VAR(int, 0x007B8DA8)
#define cfg_VoiceChatVolume    GAME_VAR(int, 0x007B8DD8)
#define cfg_VoiceChatMicro     GAME_VAR(int, 0x007B8D38)
#define cfg_MP3UserFolder      GAME_VAR(int, 0x007B8BA0)
#define cfg_ExtendedTooltip    GAME_VAR(int, 0x007B8C80)
#define cfg_BorderScroll       g_cfgBorderScroll
#define cfg_ScrollStepValue    g_cfgScrollStep
#define cfg_PopupAllMsgs       GAME_VAR(int, 0x007B8DE8)
#define cfg_ChatMessageFilter  GAME_VAR(int, 0x007B8C70)
#define cfg_AILevel            GAME_VAR(int, 0x007B8DF8)
#define g_aiLevelCopy          GAME_VAR(int, 0x007B874C) /* a copy of AILevel */
/* not config variables */
#define g_mode7B8AD8           GAME_VAR(int, 0x007B8AD8) /* 0xA: no landscape hardware */
#define g_value7B8E6C          GAME_VAR(int, 0x007B8E6C) /* non-zero: no landscape hardware */
#define g_value7B8E70          GAME_VAR(int, 0x007B8E70) /* non-zero: no object hardware */
#define g_value7B8E74          GAME_VAR(int, 0x007B8E74)

/* the players of the running game (CStateGame_Input.cpp's PlayerInfo): record 0x30 bytes from 0x7D19B8, +0xC the
   message colour, +0x20 the type (2, 3 = computer) */
#define PLAYER_COLOR(p) (*(unsigned *)(0x007D19B8 + 0x30 * (p) + 0x0C))
#define PLAYER_TYPE(p)  (*(int *)(0x007D19B8 + 0x30 * (p) + 0x20))

static_assert(offsetof(SGameOptions, screenMode) == 0xE8 - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, landscapeHardware) == 0xF8 - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, objectHardware) == 0x100 - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, filtering) == 0x108 - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, soundFXVolume) == 0x114 - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, musicEnabled) == 0x124 - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, extendedTooltip) == 0x12C - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, scrollStep) == 0x134 - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, popupAllMsgs) == 0x138 - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, msgHistory) == 0x144 - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, f150) == 0x150 - 0xE4, "SGameOptions");
static_assert(offsetof(SGameOptions, players) == 0x158 - 0xE4, "SGameOptions");
static_assert(sizeof(SPlayerOption) == 0x1C, "SPlayerOption");

/* 0x4C66F0: the hardware options are forced off when the machine cannot do them (the original saves the
   file for each change): no landscape hardware without the hardware and with it off no texture quality /
   object hardware; the player entries get name, colour, kind and whether chat lines are shown */
void CStateGame::FillOptions()
{
    SGameOptions *o = Options();
    o->c10d = 1;
    o->objectHardwareOn = 1;
    o->c0fc = 1;
    o->c0fd = 1;
    o->c104 = 1;
    o->c105 = 1;
    o->c0f4 = 1;
    o->c0f5 = 1;
    if (g_mode7B8AD8 == 0xA || g_value7B8E6C != 0) {
        cfg_LandscapeHardware = 0;
        S4R_SaveGameSettings();
        o->c0fc = 0;
    }
    if (cfg_LandscapeHardware == 1) {
        o->c104 = 1;
        o->c0f5 = 1;
    } else {
        o->c104 = 0;
        o->c0f5 = 0;
        cfg_TextureQuality = 1;
        S4R_SaveGameSettings();
    }
    if (cfg_LandscapeHardware != 1 || g_value7B8E70 != 0) {
        cfg_ObjectHardware = 0;
        S4R_SaveGameSettings();
        o->c104 = 0;
        o->objectHardwareOn = 0;
    }
    o->f00               = 0;
    o->landscapeHardware = cfg_LandscapeHardware == 1;
    o->objectHardware    = cfg_ObjectHardware == 1;
    o->textureQuality    = cfg_TextureQuality;
    o->screenMode        = cfg_Screenmode;
    o->filtering         = cfg_Filtering == 1;
    o->objectHardwareOn  = cfg_ObjectHardware == 1;
    o->f08               = g_value7B8E74;
    o->f13c              = 3;
    o->msgHistory        = cfg_MsgHistory;
    o->msgLevelMask      = cfg_MsgLevelMask;
    o->f110              = 1;
    o->soundFXEnabled    = cfg_SoundFXEnabled != 0;
    o->soundFXVolume     = cfg_SoundFXVolume;
    o->musicEnabled      = cfg_MusicEnabled != 0;
    o->musicVolume       = cfg_MusicVolume;
    o->voiceChatEnabled  = cfg_VoiceChatEnabled != 0;
    o->voiceChatVolume   = cfg_VoiceChatVolume;
    o->voiceChatMicro    = cfg_VoiceChatMicro;
    o->f128              = 2;
    o->mp3UserFolder     = cfg_MP3UserFolder != 0;
    o->extendedTooltip   = CGameType::Current()->IsType4() ? 1 : cfg_ExtendedTooltip;
    o->borderScroll      = cfg_BorderScroll != 0;
    o->scrollStep        = cfg_ScrollStepValue;
    o->popupAllMsgs      = cfg_PopupAllMsgs != 0;
    o->f148              = 4;
    o->f150              = *(int *)(g_gameSettings + 0x58);
    o->localPlayer0      = ::game::PlayerTable::Get().LocalPlayer() - 1;

    unsigned filter = (unsigned)cfg_ChatMessageFilter;
    int      myTeam = g_playerTeam(::game::PlayerTable::Get().LocalPlayer());
    unsigned bits   = 0;
    for (int p = 1; p <= g_numPlayers; p++) {
        SPlayerOption &e = o->players[p - 1];
        int type         = PLAYER_TYPE(p);
        if (type == 2 || type == 3) {
            e.chatOn = 0;
            e.kind   = type == 2 ? 3 : 4;
        } else {
            e.chatOn = (filter & (1u << (p - 1))) != 0;
            e.kind   = 2;
        }
        e.color     = (int)PLAYER_COLOR(p);
        e.otherTeam = g_playerTeam(p) != myTeam;
        /* the name as multibyte text (the original copies the name twice to get its pointer and length) */
        MsvcWString name;
        S4R_PlayerRecordName(&name, p);
        char    buf[0x100];
        size_t  n = crt_wcstombs(buf, name.CStr(), crt_wcslen(name.CStr()));
        name.Free();
        buf[n] = 0;
        e.name.Assign(buf, (unsigned)strlen(buf));
        if (e.chatOn)
            bits |= 1u << (p - 1);
    }
    cfg_ChatMessageFilter = (int)bits;
    g_aiLevelCopy         = cfg_AILevel;
}

/* 0x4C6CE0 */
void CStateGame::ApplyOptions()
{
    SGameOptions *o = Options();
    cfg_Screenmode  = o->screenMode;
    S4R_SaveGameSettings();
    cfg_LandscapeHardware = o->landscapeHardware != 0;
    S4R_SaveGameSettings();
    if (cfg_LandscapeHardware == 1) {
        cfg_ObjectHardware = o->objectHardware != 0;
        S4R_SaveGameSettings();
        cfg_TextureQuality = o->textureQuality != 0;
    } else {
        cfg_TextureQuality = 1;
        S4R_SaveGameSettings();
        cfg_ObjectHardware = 0;
        S4R_SaveGameSettings();
        cfg_Filtering = 0;
    }
    S4R_SaveGameSettings();
    cfg_Filtering = cfg_ObjectHardware == 1 ? (o->filtering != 0) : 0;
    S4R_SaveGameSettings();
    cfg_MsgHistory = o->msgHistory;
    S4R_SaveGameSettings();
    cfg_MsgLevelMask = o->msgLevelMask;
    S4R_SaveGameSettings();
    cfg_SoundFXEnabled = o->soundFXEnabled;
    S4R_SaveGameSettings();
    cfg_SoundFXVolume = o->soundFXVolume;
    S4R_SaveGameSettings();
    cfg_MusicEnabled = o->musicEnabled;
    S4R_SaveGameSettings();
    cfg_MusicVolume = o->musicVolume;
    S4R_SaveGameSettings();
    cfg_VoiceChatEnabled = o->voiceChatEnabled;
    S4R_SaveGameSettings();
    cfg_VoiceChatVolume = o->voiceChatVolume;
    S4R_SaveGameSettings();
    cfg_VoiceChatMicro = o->voiceChatMicro;
    S4R_SaveGameSettings();
    cfg_MP3UserFolder   = o->mp3UserFolder != 0;
    cfg_ExtendedTooltip = o->extendedTooltip;
    cfg_BorderScroll    = o->borderScroll;
    S4R_SaveGameSettings();
    cfg_ScrollStepValue = o->scrollStep;
    S4R_SaveGameSettings();
    cfg_PopupAllMsgs = o->popupAllMsgs;
    engine::IGuiEngine::Current()->EnableTooltipsExt(o->extendedTooltip != 0);
    FUN_00561430_GuiController_Refresh(g_guiController, false);
    unsigned bits = 0;
    for (int p = 1; p <= g_numPlayers; p++) {
        SPlayerOption &e = o->players[p - 1];
        int type         = PLAYER_TYPE(p);
        if (type == 2 || type == 3)
            e.chatOn = 0;
        if (e.chatOn)
            bits |= 1u << (p - 1);
    }
    cfg_ChatMessageFilter = (int)bits;
}

/* 0x4C7230: music, sound and voice chat volumes (0 when switched off) and the music of the local player's
   race (or the user's own folder) */
void CStateGame::ApplySoundOptions()
{
    SGameOptions *o = Options();
    S4R_Trace("StateGame: Applying new sound settings: Music %u, Sound %u, MicVol %u, PlbkVol %u",
              (unsigned)o->musicVolume, (unsigned)o->soundFXVolume, (unsigned)o->voiceChatVolume,
              (unsigned)o->voiceChatMicro);
    resources::CSoundManager::Current()->SetMusicVolume(o->musicEnabled ? o->musicVolume : 0);
    resources::CSoundManager::Current()->SetSoundVolume(o->soundFXEnabled ? o->soundFXVolume : 0);
    engine::ISoundEngine::Current()->VCSetMicVolume(o->voiceChatEnabled ? o->voiceChatVolume : 0);
    engine::ISoundEngine::Current()->VCSetVolume(o->voiceChatEnabled ? o->voiceChatMicro : 0);
    if (o->mp3UserFolder) {
        resources::CSoundManager::Current()->PlayMusicDir("Snd\\User");
        return;
    }
    int        race = ::game::PlayerTable::Get().Field(::game::PlayerTable::Get().LocalPlayer(), 0);
    MsvcString found;
    found.allocator = 0;
    found.ptr       = NULL;
    found.len       = 0;
    found.res       = 0;
    if (g_pFileSystem->FindFile(&found, "Snd\\Romans*.mp3", 0x30003))
        resources::CSoundManager::Current()->PlayMusic(race, 0, found.CStr());
    found.Free();
}

/* 0x4C70D0 (ret 0x10): the chat line "!win" (typed with a leading '!', see CStateGame_Input.cpp) sends event 0x37
   with the local player's team */
void CStateGame::CheatCommand(MsvcString text)
{
    bool win = MSVCP60_EqCStr(&text, "!win");
    if (win) {
        CEvn_Event ev(EVENT_GAME_RESULT, (unsigned)g_playerTeam(::game::PlayerTable::Get().LocalPlayer()), 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
    text.Free();
}

void CC_THISCALL S4R_CStateGame_FillOptions(CStateGame *self) { self->FillOptions(); }
void CC_THISCALL S4R_CStateGame_ApplyOptions(CStateGame *self) { self->ApplyOptions(); }
void CC_THISCALL S4R_CStateGame_ApplySoundOptions(CStateGame *self) { self->ApplySoundOptions(); }
void CC_THISCALL S4R_CStateGame_CheatCommand(CStateGame *self, MsvcString text) { self->CheatCommand(text); }
