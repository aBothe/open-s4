/**
 * @file CStateMDRandomMapParameters.cpp
 * @brief CStateMDRandomMapParameters (0x4DAB20, 0x4DAB80, 0x4DAEF0-0x4DAF10, 0x4DBC00, 0x4DBC70, 0x4DBC90, 0x4DBD20; vtable 0x5DA114; state block 0x7B8860)
 * @details
 *   steps 1-3b of 3: the "Random Maps" screen of the Single Player map settings (its "?" button): factory, constructor (the GUI mode, the net game and the settings object are replaced, the Mission CD start screen 6 is shown, the state block and the seed, the game name; it sets the game's vptr 0x5DA114, see BUGS.md), deleting dtor and body (closes dialog 9), Run (a frame at most every 30 ms), Open (dialog g_currentDialog with the original procedure 0x548070), the map preview: DrawPreview (0x4DBC90, locks the owner image of control 0x7E6, renders, unlocks) and RenderPreview (0x4DBD20: the map scale and the RLE player icons drawn from GetIconImage 0x34+player, the x87 operations in the original's order). Step 3b: HandleEvent 0x4DAF60 is rebuilt in `CStateMDRandomMapParameters_Event.cpp` (hooked; the dispatch of all 17 handled types, the helpers of its subsystem: the start 0x4DB3D2 with the settings and the queue, the leave 0x4DB2D7 with its state push, the network error back 0x4DB214, the back 0x4DB845, the generate 0x4DBA09). Boundary of HandleEvent (original, called by address): the map generator and settings 0x4D3160 (AI level), 0x4D3170 (host address), LoadMap 0x4EE590, the network game 0x57C6B0 (constructor) and 0x57C730 (start), the refresh 0x5478F0, the callbacks 0x4CD040 and 0x4D18F0 (factories of the queued states), 0x4C0200 and 0x4C0230 (queue insert and copy), 0x4C1EB0 (wide-string copy), 0x4F1530 (settings flag), 0x57D390 (the start's last call). Still original and called by the rebuild: the dialog procedure 0x548070 (passed to the dialogs) and the main screen procedure 0x540420 (passed to ShowMainScreen). The rebuild reads the constructor's globals (0x7B76FC players, 0x7B7700 teams, 0x7B7708 minerals, 0x7B770C cycle, the flags 0x7B7726/27/50/51, the error flag 0x7B8858). Checked in game (rebuilt and `-Original`, same clicks): Map Size 512 to 576, Land Mass 70 to 80, the mirror cycle (None to Short Diagonal), Mineral Resources (Medium to Large), players and teams (3 and 3), Esc back to Single Player, the Random Number button (the number changes, both builds), the random map route with OK into the Game Settings and the game start (`random-map.ps1`, exit 0). Not run: the generate action 0x1B74 (the preview; no preview appeared in either build at the parallelogram), the start with the network error box (m_flag not 0), the Back button, the remaining icons of the right column and the map key arrows. Boundary used now: the GUI, GFX and Mission CD engines, CTextManager, GetPlayerName (0x4BDAE0), the rebuilt GetIconImage (0x586730), the CRT. Checked in game: Single Player, the map settings and "?" open the Random Maps screen; Map Size (arrow), Land Mass and the Random Number match the original's clicks; the generate oval draws the preview with the player labels; random-map.ps1 starts the game. The preview is checked by eye only: the seed and the map differ on every run.
 */

/*
 * CStateMDRandomMapParameters.cpp - CStateMDRandomMapParameters, the random map parameters screen (opened from the
 * Single Player map settings). Step 2 of the rebuild: the constructor 0x4DAB80 with the state block (0x7B8860), the
 * game name string (0x7B772C) and the settings object. Step 1: the factory 0x4DAB20, the deleting dtor 0x4DAEF0 and its
 * body 0x4DAF10, Run 0x4DBC00 and the dialog open helper 0x4DBC70. Step 3a: the map preview (DrawPreview 0x4DBC90, RenderPreview 0x4DBD20). Still original: HandleEvent 0x4DAF60 (step 3b, called
 * through its address), the dialog procedure 0x548070 and the helpers it
 * calls (0x5472F0 and its neighbours), which read the state block.
 */
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "addons/CMissionCD.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "resources/CTextManager.hpp"
#include "resources/CGfxManager.hpp"
#include "util/Ftol.hpp"
#include "msvc6.h"

using ::game::states::CGameState;
using ::game::states::addons::CStateMDRandomMapParameters;
using msvc6::MsvcWString;

#define RANDOM_MAP_OBJECT_SIZE   0x0C       /* 0x4DAB20: the factory allocates 12 bytes (the object is larger than its vptr) */
#define RANDOM_MAP_CLOSE_DLG     9          /* 0x4DAF10: the dtor body closes dialog 9 */
#define RANDOM_MAP_START_DLG     6          /* 0x4DAB80: the Mission CD start screen 6 (ShowStartScreen) for the constructor */
#define RANDOM_MAP_DIALOG_PROC   0x00548070 /* 0x4DBC70 / 0x4DAB80: the dialog procedure of the screen (original, not rebuilt yet) */
#define RANDOM_MAP_FRAME_MS      30         /* 0x4DBC00: the frame period of Run */
#define RANDOM_MAP_GAME_SETTINGS 0x4C4      /* 0x4DAB80: the size of the settings object (CGameSettings) */
#define RANDOM_MAP_SEED_RANGE    1000000    /* 0x4DAB80: the seed is a remainder of the two rand() values */
#define RANDOM_MAP_TEXT_GAME     0x315      /* 0x4DAB80: the text of the game name ("%s's game"), a format with the player's name */
#define RANDOM_MAP_TEXT_BUFFER   0x200      /* 0x4DAB80: the count of mbstowcs (the buffer of the original has 256 wide characters) */
#define RANDOM_MAP_NAME_CHARS    0x100      /* 0x4DAB80: the output buffer of the game name (the original's is larger, see BUGS.md) */

/* the game's CRT imports used by the constructor (cdecl; swprintf is variadic) */
#define crt_wcscmp  ((int (CC_CDECL *)(const wchar_t *, const wchar_t *))IAT_PTR(0x005C1778))
#define crt_swprintf ((int (CC_CDECL *)(wchar_t *, const wchar_t *, ...))IAT_PTR(0x005C177C))

/* the settings of the map screen that the constructor writes (the globals have no owner class yet: the Map Settings screen
   reads them; their names come from their addresses) */
#define g_mapSetup_7710    GAME_VAR(int, 0x007B7710)   /* 0 */
#define g_mapSetup_770C    GAME_VAR(int, 0x007B770C)   /* 1 */
#define g_mapSetup_7700    GAME_VAR(int, 0x007B7700)   /* 2 */
#define g_mapSetup_76FC    GAME_VAR(int, 0x007B76FC)   /* 2 (the "Players" of the Map Settings are 2 by default) */
#define g_mapSetup_7708    GAME_VAR(int, 0x007B7708)   /* 2 */
#define g_mapSetup_7726    GAME_VAR(uint8_t, 0x007B7726) /* 1 */
#define g_mapSetup_7727    GAME_VAR(uint8_t, 0x007B7727) /* 1 */

/* 0x4DAB20: the factory (cdecl). The object is allocated with the game's operator new (0 when that fails), constructed
 * and returned. The SEH frame of the original (a failed constructor deletes the object) is not reproduced, see SKILL.md. */
CGameState *CC_CDECL CStateMDRandomMapParameters::Create(int param)
{
    void *mem = game_new(RANDOM_MAP_OBJECT_SIZE);
    if (mem == nullptr)
        return nullptr;
    new (mem) CStateMDRandomMapParameters(param);
    return (CGameState *)mem;
}

/* 0x4DAB80: the constructor. The flag selects the dialog (7 for 0, 6 otherwise); the GUI mode is set; a network game of an
 * earlier screen and the settings object are deleted; the Mission CD's start screen 6 is shown with the procedure. When
 * the settings exist after that (ShowStartScreen could create them), only the dialog is opened. Otherwise a new settings
 * object is made, the state block is set (the seed is a random number), the dialog opens and the game name is written. */
CStateMDRandomMapParameters::CStateMDRandomMapParameters(int flag)
{
    /* the game's vtable 0x5DA114 replaces the compiled one: the game's dynamic_cast (__RTDynamicCast) reads the MSVC RTTI
       locator at vptr[-1], which the compiled vtable (-fno-rtti) does not have. The three slots of 0x5DA114 are the hooks
       of this class (dtor 0x4DAEF0, Run 0x4DBC00) and HandleEvent 0x4DAF60 (original, called by its address). */
    *(void **)this = (void *)0x005DA114;
    m_flag = (uint8_t)flag;
    g_currentDialog = (m_flag != 0) ? 6 : 7;
    SetGuiModeIfNeeded();
    if (::game::net::CNetGame::Current() != nullptr) {
        CppDeleteObject(::game::net::CNetGame::Current(), 0);
        ::game::net::CNetGame::Current() = nullptr;
    }
    DeleteGameSettings();
    ::addons::CMissionCD::Current()->ShowStartScreen(RANDOM_MAP_START_DLG, (int)(uintptr_t)RANDOM_MAP_DIALOG_PROC);
    if (::game::CGameSettings::Current() != nullptr) {
        Open();
        return;
    }
    void *mem = game_new(RANDOM_MAP_GAME_SETTINGS);
    ::game::CGameSettings::Current() = mem ? new (mem) ::game::CGameSettings : nullptr;

    /* the state block: all 0xB8 bytes are zero, then the values of the screen */
    State &block = Block();
    uint32_t *words = (uint32_t *)&block;
    for (int i = 0; i < (int)(sizeof(State) / sizeof(uint32_t)); i++)
        words[i] = 0;
    g_mapSetup_7710 = 0;
    g_mapSetup_770C = 1;
    g_mapSetup_7700 = 2;
    g_mapSetup_76FC = 2;
    g_mapSetup_7726 = 1;
    g_mapSetup_7727 = 1;
    g_mapSetup_7708 = 2;
    block.size     = sizeof(State);
    block.landMass = 70;
    block.unk20    = 2;
    /* the seed: two rand() calls, in this order (the first one is multiplied by 32767); the sum is below 2^31 */
    int r1 = crt_rand();
    uint32_t part = (uint32_t)r1 * 32767u;
    int r2 = crt_rand();
    block.seed = (uint32_t)(part + (uint32_t)r2) % RANDOM_MAP_SEED_RANGE;
    block.unk10 = 10;
    block.mapSize = 0x200;
    for (int i = 0; i < 9; i++) {
        block.entries[i].size  = 0x10;
        block.entries[i].value = -1;
        block.entries[i].unk8  = 0;
        block.entries[i].unkC  = 0;
    }
    Open();

    /* the game name: the text of the game name is converted, the default format is used when the text is missing (the
       text "dummy"), the player's name is inserted and the result is the game name */
    wchar_t text[RANDOM_MAP_TEXT_BUFFER];
    crt_mbstowcs(text, ::resources::CTextManager::Current()->GetText(RANDOM_MAP_TEXT_GAME), RANDOM_MAP_TEXT_BUFFER);
    if (crt_wcscmp(text, L"dummy") == 0)
        crt_wcscpy(text, L"%s's Game");
    MsvcWString playerName;
    playerName.InitEmpty();
    MsvcWString *player = FUN_004bdae0_GetPlayerName(&playerName);
    wchar_t name[RANDOM_MAP_NAME_CHARS];
    crt_swprintf(name, text, player->CStr());
    playerName.Free();
    size_t len = crt_wcslen(name);
    GameName().Assign(name, (unsigned)len);

    S4R_Log("random map parameters state created, flag %d, seed %u", m_flag, block.seed);
}

/* 0x4DAF10: the dtor body. The dialog 9 is closed; the vtable is set by the compiler as the original does. */
CStateMDRandomMapParameters::~CStateMDRandomMapParameters()
{
    engine::IGuiEngine::Current()->CloseDialog(RANDOM_MAP_CLOSE_DLG);
}

/* 0x4DBC00: a frame at most every 30 ms (the first call starts the clock). The GUI is drawn, the frame is rendered and
 * shown, then the clock is set to the time of the frame. */
bool CStateMDRandomMapParameters::Run()
{
    if (!(RenderFlags() & 1)) {
        RenderFlags() |= 1;
        LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (LastRender() + RANDOM_MAP_FRAME_MS < now) {
        LastRender() = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4DBC70: the dialog is opened on g_currentDialog (the dialog id that the caller set) with the screen's procedure */
void CStateMDRandomMapParameters::Open()
{
    engine::IGuiEngine::Current()->OpenDialog(g_currentDialog, (GuiDialogProc)(uintptr_t)RANDOM_MAP_DIALOG_PROC);
}

/* 0x4DBC90 and 0x4DBD20: the map preview. The x87 operations are the original's, in the same order: fild, fmul and fdivr
 * with the game's constants (1/160 at 0x5D9478, 160.0 at 0x5D9474), the truncation through the game's _ftol (0x5B043E,
 * kFtol). A product of an integer and a float is exact in the x87 extended precision, so each scaled index is computed
 * from the integer product (n * f) with the same fild / fmul / ftol sequence. */
#define PREVIEW_SIZE         0xA0       /* 0x4DBC90 / 0x4DBD20: the preview is 160 x 160 (the scale's base and the size of the image) */
#define PREVIEW_CTRL         0x7E6      /* 0x4DBC90: the control of the owner image (LockOwnerImage / UnlockOwnerImage) */
#define PREVIEW_ICON_BASE    0x34       /* 0x4DBD20: the player icons are the accessory icons 0x34 + player (GetIconImage n) */
#define PREVIEW_STEP_CONST   (*(const float *)0x005D9478) /* 1/160: the step of a source index (0x4DBD6D, 0x4DBDAF) */
#define PREVIEW_SCALE_CONST  (*(const float *)0x005D9474) /* 160.0: the numerator of the map scale (0x4DBE23) */
#define PREVIEW_X87_CLOBBERS "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory"

/* int(n * f): fild n, fmul f, call _ftol (the original's sequence for each scaled index) */
static int PreviewScaledIndex(int n, float f)
{
    int r;
    __asm__ volatile("fildl  %[n]\n\t"
                     "fmuls  %[f]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[r]\n\t"
                     : [r] "=m"(r)
                     : [n] "m"(n), [f] "m"(f), [ftol] "m"(kFtol)
                     : PREVIEW_X87_CLOBBERS);
    return r;
}

/* 160 / size rounded to a float: fild size, fdivr 160.0 (the scale of the map at 0x4DBE11), fst */
static float PreviewScaleFor(int size)
{
    float s;
    __asm__ volatile("fildl  %[size]\n\t"
                     "fdivrs %[c]\n\t"
                     "fstps  %[s]\n\t"
                     : [s] "=m"(s)
                     : [size] "m"(size), [c] "m"(PREVIEW_SCALE_CONST)
                     : PREVIEW_X87_CLOBBERS);
    return s;
}

/* 0x4DBD20: the map (w x h cells of the 16 bit source image, scaled to 160 x 160) into dst, then the player icons. The
 * image of each cell is src[(y*h/160) * w + x*w/160] for x, y in 3..156; in the output the pixel is written in the
 * 4444 layout of the mode (raw when GetGfxMode is 1). The icons are drawn with their RLE data: a code 0 or 1 skips
 * the next count pixels (a count of 0 ends the row), any other code is a pixel of the palette (out[1]). */
void CStateMDRandomMapParameters::RenderPreview(const uint16_t *src, uint16_t *dst, unsigned pitch, int w, int h)
{
    bool raw = (engine::IGfxEngine::Current()->GetGfxMode() == 1);

    int counter = 0x9D;                      /* ebx: the rows of the map, counted down from 157 (160 - y) */
    int y = 3;
    unsigned rowBytes = 3 * pitch;           /* y * pitch */
    do {
        int rowSource = PreviewScaledIndex(y * h, PREVIEW_STEP_CONST) * w;
        int dstIndex = (int)(rowBytes >> 1) + counter / 2;
        uint8_t *out = (uint8_t *)dst + 2 * dstIndex + 6;
        for (int x = 3; x < 0x9D; x++) {
            int index = PreviewScaledIndex(x * w, PREVIEW_STEP_CONST) + rowSource;
            uint16_t p = src[index];
            uint16_t px = p;
            if (!raw)
                px = (uint16_t)(((p & 0x3DE0) << 1) | (p & 0x0F));
            *(uint16_t *)out = px;
            out += 2;
        }
        y++;
        rowBytes += pitch;
        counter--;
    } while (counter > 3);

    /* the players' icons: the scale of the map (160 / map size), then each player (0x4DBE11) */
    float s = PreviewScaleFor(::game::CGameSettings::Current()->m_mapSize);
    int players = ::game::CGameSettings::Current()->m_058;
    if (players == 0)
        players = ::game::CGameSettings::Current()->m_playerCount;
    for (int player = 0; player < players; player++) {
        ::game::CGameSettings *set = ::game::CGameSettings::Current();
        int X = PreviewScaledIndex(set->m_110[player], s);
        int Y = PreviewScaledIndex(set->m_0ec[player], s) + (PREVIEW_SIZE - X) / 2;

        uintptr_t icon[2] = {0, 0};          /* out[0]: the icon record, out[1]: its palette */
        S4R_GfxGetIconImage(::resources::CGfxManager::Current(), icon, PREVIEW_ICON_BASE + player);
        uint8_t *record = (uint8_t *)icon[0];
        const uint16_t *palette = (const uint16_t *)icon[1];
        uint16_t height = *(uint16_t *)(record + 2);
        const uint8_t *data = record + 0x0C;  /* one stream for all rows (the original sets it once, 0x4DBEB6) */
        for (int row = 0; row < height; row++) {
            int width = *(uint16_t *)record;
            if (width <= 0)
                continue;
            int col = 0;
            while (col < width) {
                uint8_t code = *data++;
                if (code == 0 || code == 1) {
                    unsigned count = *data++;
                    if (count == 0)
                        break;               /* the row ends */
                    unsigned skip = count - 1;
                    row += (int)(skip / (unsigned)width);
                    col += (int)(skip % (unsigned)width);
                    if (col >= width) {
                        row++;
                        col -= width;
                    }
                } else {
                    int oy = (int16_t)*(uint16_t *)(record + 6);
                    int ox = (int16_t)*(uint16_t *)(record + 4);
                    uint32_t t = (uint32_t)(row - oy + X) * pitch;
                    t >>= 1;
                    int index = (int)t - ox + col + Y;
                    dst[index] = palette[code];
                }
                col++;
            }
        }
    }
}

/* 0x4D3160 (cdecl, no arguments; ret 0): the AI level, the global at 0x7B8DF8; the value is the eax result */
int CStateMDRandomMapParameters::AILevel()
{
    return GAME_VAR(int, 0x007B8DF8);
}

int CC_CDECL S4R_CStateMDRandomMapParameters_AILevel()
{
    const int level = game::states::addons::CStateMDRandomMapParameters::AILevel();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return level;
}

/* 0x4DBC90: the map preview of the screen. The map image of the map file list object (vtable slot 14) is rendered into the
 * owner image of the dialog (control 0x7E6), which is locked during the render and unlocked after it. */
void CStateMDRandomMapParameters::DrawPreview()
{
    uint16_t *src = (uint16_t *)((void *(CC_THISCALL *)(void *))VFUNC(g_pObj_65D6D0, 14))(g_pObj_65D6D0);
    uint16_t *pixels = nullptr;
    unsigned pitch = 0;
    int32_t rect[4];                         /* the SGuiRect of the lock (16 bytes: the original's frame has them, 0x4DBC90) */
    engine::IGuiEngine::Current()->LockOwnerImage(g_currentDialog, PREVIEW_CTRL, rect, &pixels, &pitch);
    if (pixels != nullptr) {
        RenderPreview(src, pixels, pitch, PREVIEW_SIZE, PREVIEW_SIZE);
        engine::IGuiEngine::Current()->UnlockOwnerImage(g_currentDialog, PREVIEW_CTRL);
    }
}

/* hook entry points (HandleEvent 0x4DAF60 is in CStateMDRandomMapParameters_Event.cpp) */
CStateMDRandomMapParameters *CC_THISCALL S4R_CStateMDRandomMapParameters_ctor(CStateMDRandomMapParameters *self, int flag)
{
    return new (self) CStateMDRandomMapParameters(flag);
}
bool CC_THISCALL S4R_CStateMDRandomMapParameters_Run(CStateMDRandomMapParameters *self) { return self->CStateMDRandomMapParameters::Run(); }
void CC_THISCALL S4R_CStateMDRandomMapParameters_Open(CStateMDRandomMapParameters *self) { self->CStateMDRandomMapParameters::Open(); }
void CC_THISCALL S4R_CStateMDRandomMapParameters_dtor(CStateMDRandomMapParameters *self) { self->CStateMDRandomMapParameters::~CStateMDRandomMapParameters(); }
CStateMDRandomMapParameters *CC_THISCALL S4R_CStateMDRandomMapParameters_DeletingDtor(CStateMDRandomMapParameters *self, int flags)
{
    self->CStateMDRandomMapParameters::~CStateMDRandomMapParameters();
    if (flags & 1)
        operator delete(self);
    return self;
}
