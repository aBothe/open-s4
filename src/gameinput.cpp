/*
 * gameinput.cpp - CStateGame::HandleEvent (0x4C75F0): every event the running game receives
 *
 * Input (mouse, keyboard, wheel), commands of the in-game GUI and of the game session (other players
 * leaving, the random seed, results). Event types 0x191-0x1E8 and 0x1389-0x13BC go to the GUI
 * controller at this+0xB0. The game logic the cases call (selection, orders, view) is still original.
 */
#include "s4.h"

/* ------------------------------------------------------------------------ */
/* game data used here                                                       */
/* ------------------------------------------------------------------------ */

/* the players of the running game, 0x30 bytes each, index = player number */
struct PlayerInfo {
    int         f00, f04, f08;
    unsigned    color;  /* +0x0c: message colour */
    MsvcWString name;   /* +0x10 */
    int         type;   /* +0x20: 2, 3 = computer */
    uint8_t     active; /* +0x24 */
    uint8_t     pad[0x0B];
};
static_assert(sizeof(PlayerInfo) == 0x30, "PlayerInfo");
#define g_players          ((PlayerInfo *)0x007D19B8)
#define g_playerCount      GAME_VAR(int, 0x007D207C)
#define g_localPlayer      GAME_VAR(int, 0x007D2080)
#define g_playerTeam(n)    GAME_VAR(int, 0x008076DC + 4 * (n))
#define g_objects          ((char **)0x00738A4C)  /* object table, index = object id */
#define g_pAI              GAME_VAR(void *, 0x0065F01C)
#define g_pResultSound     GAME_VAR(void *, 0x0066063C)

/* imports of the C runtime and of BB_Support, through the game's IAT */
#define crt_wcslen         ((size_t (CC_CDECL *)(const wchar_t *))IAT_PTR(0x005C1794))
#define crt_wcstombs       ((size_t (CC_CDECL *)(char *, const wchar_t *, size_t))IAT_PTR(0x005C1728))
#define crt_mbsstr         ((unsigned char *(CC_CDECL *)(const unsigned char *, const unsigned char *))IAT_PTR(0x005C1734))
#define crt_mbsupr         ((unsigned char *(CC_CDECL *)(unsigned char *))IAT_PTR(0x005C1720))
#define BBSupportDbgReport ((int (CC_STDCALL *)(int, const char *, unsigned, const char *))IAT_PTR(0x005C1054))
/* std::operator+(const wchar_t *, const std::wstring &) */
#define MSVCP60_WConcat    ((MsvcWString * (CC_CDECL *)(MsvcWString *, const wchar_t *, const MsvcWString *))IAT_PTR(0x005C14BC))

/* original functions still called */
#define FUN_004a4410_GetPlayerName   ((MsvcWString * (CC_CDECL *)(MsvcWString *, int))0x004A4410)
#define FUN_004f5bb0_ShowMessage     ((void (CC_CDECL *)(int textId, unsigned color, int))0x004F5BB0)
#define FUN_004f5c40_ShowMessageText ((void (CC_CDECL *)(int textId, unsigned color, int, int, const char *))0x004F5C40)
#define FUN_004f5b10_ShowText        ((void (CC_CDECL *)(const char *, int, int, int, int))0x004F5B10)
#define FUN_004f0b70                 ((void (CC_CDECL *)(unsigned))0x004F0B70)
#define FUN_0057bc80                 ((void (CC_THISCALL *)(void *, int))0x0057BC80)
#define FUN_004ba860_Statistic       ((void (CC_THISCALL *)(void *))0x004BA860)
#define FUN_00426020_FirstObject     ((int (CC_THISCALL *)(void *, int player, int kind))0x00426020)
#define FUN_004ca8c0_UpdateView      ((void (CC_THISCALL *)(CStateGame *))0x004CA8C0)
#define FUN_004c66f0                 ((void (CC_THISCALL *)(CStateGame *))0x004C66F0)
#define FUN_005839f0_IsType4         ((bool (CC_THISCALL *)(void *))0x005839F0)

#define g_statistic ((void *)0x00795938)

static void *NetSession() { return *(void **)((char *)g_pNetGame + 8); }

/* the ANSI form of a player's name, converted as the original does it: the length is taken from
   one copy of the name and the characters from a second one */
static size_t PlayerNameAnsi(char *buf, int player)
{
    MsvcWString a, b;
    FUN_004a4410_GetPlayerName(&a, player);
    const wchar_t *forLength = a.CStr();
    FUN_004a4410_GetPlayerName(&b, player);
    size_t n = crt_wcstombs(buf, b.CStr(), crt_wcslen(forLength));
    b.Free();
    a.Free();
    buf[n] = 0;
    return n;
}

/* an object of the table if it is a settler-type entry (+0x0a == 8), else NULL */
static char *ObjectOfKind8(int id)
{
    char *o = g_objects[id];
    return o && o[0x0A] == 8 ? o : NULL;
}

/* ------------------------------------------------------------------------ */
/* the cases                                                                 */
/* ------------------------------------------------------------------------ */

/* 0x37: the game result; wParam = winning team, lParam = text ids (low: won, high: lost) */
static void OnGameResult(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    if (*(int *)(me + 0x70) == 5 || me[0x54])
        return;
    *(unsigned *)(me + 0x58) = ev->wParam;
    me[0x54]                  = 1;
    if (FUN_005839f0_IsType4(me + 0x20))
        return;
    g_pGuiEngine->SelectControl(0, 0x263, true);
    g_pGuiEngine->SelectControl(8, 0x3A2, true);
    unsigned color = g_players[g_localPlayer].color;
    if ((unsigned)g_playerTeam(g_localPlayer) == ev->wParam) {
        ((void (CC_THISCALL *)(void *, int))VFUNC(g_pResultSound, 10))(g_pResultSound, 1);
        S4R_SendCommand(0x261, 1);
        unsigned text = ev->lParam;
        FUN_004f5bb0_ShowMessage(text ? (int)(text & 0xFFFF) : 0x8CF, color, 1);
    } else {
        if (me[0x84])
            ((void (CC_THISCALL *)(void *, int))VFUNC(g_pResultSound, 10))(g_pResultSound, 1);
        S4R_SendCommand(0x261, 0);
        unsigned text = ev->lParam;
        FUN_004f5bb0_ShowMessage(text ? (int)(text >> 16) : 0x78E, color, 1);
    }
    /* the session value of the first player in the winning team */
    int value = 0, team = *(int *)(me + 0x58) - 1;
    for (int i = 0; i < g_playerCount; i++) {
        if (GS_INT(0x80 + 4 * i) == team) {
            value = GS_INT(0xC8 + 4 * i);
            break;
        }
    }
    FUN_0057bc80(NetSession(), value);
    FUN_004ba860_Statistic(g_statistic);
}

/* 0x38: a player has left; wParam = player */
static void OnPlayerLeft(const CEvn_Event *ev)
{
    int p = (int)ev->wParam;
    if (p == g_localPlayer) {
        FUN_004f5bb0_ShowMessage(0x8CE, g_players[p].color, 1);
    } else {
        char name[0x10]; /* the original's buffer: 16 bytes */
        PlayerNameAnsi(name, p);
        FUN_004f5c40_ShowMessageText(0x8D1, g_players[ev->wParam].color, 0, 1, name);
    }
    g_players[ev->wParam].active = 0;
    int type = g_players[ev->wParam].type;
    if (type == 2 || type == 3)
        ((void (CC_THISCALL *)(void *, int))VFUNC(g_pAI, 8))(g_pAI, (int)ev->wParam);
    FUN_004ba860_Statistic(g_statistic);
    /* stop the settlers of kinds 1..0x52 (not 0x2e-0x30) of that player */
    for (int kind = 1; kind < 0x53; kind++) {
        if (kind == 0x2E || kind == 0x2F || kind == 0x30)
            continue;
        for (char *o = ObjectOfKind8(FUN_00426020_FirstObject((void *)0x006E4F80, (int)ev->wParam, kind)); o;
             o = ObjectOfKind8(*(uint16_t *)(o + 0x2A))) {
            if (*(unsigned *)(o + 0x14) & 0x1000) {
                void *job = *(void **)(o + 0x58);
                ((void (CC_THISCALL *)(void *))VFUNC(job, 8))(job);
            }
        }
    }
}

/* 0x39: a computer player takes over; wParam = player */
static void OnAITakesOver(CStateGame *self, const CEvn_Event *ev)
{
    char name[0x24];
    PlayerNameAnsi(name, (int)ev->wParam);
    PlayerInfo &pl = g_players[ev->wParam];
    pl.type = 2;
    MsvcWString prefixed;
    MSVCP60_WConcat(&prefixed, (const wchar_t *)0x006523A0 /* L"(AI) " */, &pl.name);
    pl.name.Assign(prefixed);
    prefixed.Free();
    FUN_004f5c40_ShowMessageText(0x8D2, g_players[ev->wParam].color, 0, 1, name);
    FUN_004c66f0(self);
    int p = (int)ev->wParam;
    if (g_players[p].active)
        ((void (CC_THISCALL *)(void *, int))VFUNC(g_pAI, 7))(g_pAI, p);
}

/* 0x12: zoom; lParam = new zoom step. The view position is scaled with the zoom. Written with the
   original's x87 instructions and its _ftol (0x5B043E), so the rounding is the same */
static void *const kFtol = (void *)0x005B043E;
static void OnZoom(CStateGame *self, const CEvn_Event *ev)
{
    char     *me = (char *)self;
    long long v  = (unsigned)ev->lParam;
    int       step;
    __asm__ volatile("fildll %[v]\n\t"
                     "fmull  %[k]\n\t"
                     "calll  *%[ftol]\n\t"
                     : "=a"(step)
                     : [v] "m"(v), [k] "m"(*(const double *)0x005D90A8), [ftol] "m"(kFtol)
                     : "edx", "ecx", "st", "memory");
    int       zoom = 0xE0000 - step;
    long long z    = (unsigned)zoom;
    /* ratio = zoom / old zoom (+0x3c); x (+0x34) and y (+0x38) *= ratio */
    __asm__ volatile("fildll %[z]\n\t"
                     "fidivl 0x3c(%[me])\n\t"
                     "fildl  0x34(%[me])\n\t"
                     "fmul   %%st(1), %%st\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, 0x34(%[me])\n\t"
                     "fildl  0x38(%[me])\n\t"
                     "fmul   %%st(1), %%st\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, 0x38(%[me])\n\t"
                     "fstp   %%st(0)\n\t"
                     :
                     : [z] "m"(z), [me] "r"(me), [ftol] "m"(kFtol)
                     : "eax", "edx", "ecx", "st", "st(1)", "memory");
    *(int *)(me + 0x3C) = zoom;
    FUN_004ca8c0_UpdateView(self);
}

/* the selection frame being dragged (screen coordinates), all zero when there is none */
#define g_selRect GAME_VAR(RECT, 0x007B65D0)

#define FUN_004c6690_ScreenToMinimap ((bool (CC_THISCALL *)(CStateGame *, int *pt, int *out))0x004C6690)
#define FUN_004c65c0_SendOrder ((void (CC_THISCALL *)(CStateGame *, int type, unsigned a, unsigned b, int player, int, int))0x004C65C0)

#define SG_INT(off)  (*(int *)(me + (off)))
#define SG_BYTE(off) (*(uint8_t *)(me + (off)))

static void GuiInput(char *me, bool on)
{
    g_pGuiEngine->EnableEventInput(on);
    SG_BYTE(0x1F) = on;
}

/* 0x07: left button down; lParam = y << 16 | x */
static void OnLeftDown(CStateGame *self, CEvn_Event *ev)
{
    char *me = (char *)self;
    if (SG_BYTE(0x1E))
        return;
    SG_BYTE(0xA8) = 1;
    if (SG_BYTE(0xA9)) {
        /* right button held too: scroll mode with a fixed cursor in the screen centre */
        if (SG_BYTE(0xAA)) {
            g_pGfxEngine->FixCursor(false, false);
            ev->lParam = SG_INT(0x9C) << 16 | SG_INT(0x98);
            ClientToScreen(g_hMainWnd, (POINT *)(me + 0x98));
            SetCursorPos(SG_INT(0x98), SG_INT(0x9C));
            SG_BYTE(0xAA) = 0;
        }
        g_pGfxEngine->FixCursor(true, true);
        SG_INT(0x90) = ev->lParam & 0xFFFF;
        SG_INT(0x94) = ev->lParam >> 16;
        SG_INT(0xA0) = g_pGfxEngine->GetOutputWidth() / 2;
        SG_INT(0xA4) = g_pGfxEngine->GetOutputHeight() / 2;
        ClientToScreen(g_hMainWnd, (POINT *)(me + 0xA0));
        SetCursorPos(SG_INT(0xA0), SG_INT(0xA4));
        SG_BYTE(0xAB) = 1;
        return;
    }
    int pt[2] = {(int)(ev->lParam & 0xFFFF), (int)(ev->lParam >> 16)}, map[2];
    if (FUN_004c6690_ScreenToMinimap(self, pt, map)) {
        /* click on the minimap: centre the view there */
        if (SG_BYTE(0x1F))
            GuiInput(me, false);
        int scale     = SG_INT(0x3C) >> 16;
        SG_BYTE(0xAC) = 1;
        SG_INT(0x34)  = (int)((unsigned)(scale * map[0] * SG_INT(0x28)) / 160);
        SG_INT(0x38)  = (int)((unsigned)(scale * map[1] * SG_INT(0x28)) / 160);
        SG_INT(0x34) -= SG_INT(0x38) / 2;
        SG_INT(0x38) /= 2;
        FUN_004ca8c0_UpdateView(self);
        SG_BYTE(0xA8) = 0;
        return;
    }
    /* start of a click or of a selection frame */
    SG_INT(0x90) = pt[0];
    SetCapture(g_hMainWnd);
    if (SG_BYTE(0x1F))
        GuiInput(me, false);
    SG_INT(0x94) = pt[1];
    g_pGfxEngine->DrawRectangle(NULL, 0);
}

/* the end of the scroll mode with both buttons (shared by 0x08 and 0x0A) */
static void EndCentreScroll(char *me)
{
    SG_BYTE(0xAB) = 0;
    g_pGfxEngine->FixCursor(false, false);
    ClientToScreen(g_hMainWnd, (POINT *)(me + 0x90));
    SetCursorPos(SG_INT(0x90), SG_INT(0x94));
    ReleaseCapture();
}

/* 0x08: left button up; wParam = key flags (8 = ctrl), lParam = y << 16 | x */
static void OnLeftUp(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    if (SG_BYTE(0x1E))
        return;
    SG_BYTE(0xA9) = 0;
    SG_BYTE(0xAC) = 0;
    SG_BYTE(0xA8) = 0;
    if (SG_BYTE(0xAB)) {
        /* end of the scroll mode: the cursor goes back to where it was */
        EndCentreScroll(me);
        return;
    }
    ReleaseCapture();
    if (!SG_BYTE(0x1F))
        GuiInput(me, true);
    SG_BYTE(0xA8) = 0;
    int x = (int)(ev->lParam & 0xFFFF), y = (int)(ev->lParam >> 16);
    if (x < SG_INT(0xBC))
        x = SG_INT(0xBC);
    int      type;
    unsigned a, b;
    if ((unsigned)abs(x - SG_INT(0x90)) <= 4 && (unsigned)abs(y - SG_INT(0x94)) <= 4) {
        /* a click: the map point under the press position */
        int mapX = y, mapY = 0;
        g_pGfxEngine->GetClosestMapPoint(SG_INT(0x90), SG_INT(0x94), mapX, mapY);
        type = 0x1DD;
        a    = ev->wParam;
        b    = (mapY & 0xFFFF) << 16 | (mapX & 0xFFFF);
    } else {
        /* a selection frame from the press position to here */
        g_pGfxEngine->DrawRectangle(NULL, 0);
        b    = (unsigned)(uint16_t)SG_INT(0x94) << 16 | (uint16_t)SG_INT(0x90);
        a    = (unsigned)((y < 0 ? 0 : y) & 0xFFFF) << 16 | ((x < 0 ? 0 : x) & 0xFFFF);
        if (ev->wParam & 8)
            a |= 0x80000000;
        type = 0x1DE;
    }
    if (g_selRect.top + g_selRect.right + g_selRect.bottom + g_selRect.left == 0 && type == 0x1DE)
        return;
    FUN_004c65c0_SendOrder(self, type, a, b, g_localPlayer, 0, 0);
    g_selRect.top = g_selRect.right = g_selRect.bottom = g_selRect.left = 0;
}

#define FUN_004ca7c0_Zoom  ((void (CC_THISCALL *)(CStateGame *, int))0x004CA7C0)
#define FUN_004ca6c0_Zoom ((void (CC_THISCALL *)(CStateGame *, int))0x004CA6C0)

static bool Within4(int a, int b) { return (unsigned)abs(a - b) <= 4; }

/* the map point under a screen position, packed y << 16 | x */
static unsigned MapPointAt(int x, int y, int &mapX, int &mapY)
{
    g_pGfxEngine->GetClosestMapPoint(x, y, mapX, mapY);
    return (mapY & 0xFFFF) << 16 | (mapX & 0xFFFF);
}

/* 0x05: mouse move; lParam = y << 16 | x */
static void OnMouseMove(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    int   x = (int)(ev->lParam & 0xFFFF), y = (int)(ev->lParam >> 16);
    if ((int16_t)y < 0)
        y = 0;
    if ((int16_t)x < 0)
        x = 0;
    SG_INT(0x40) = x;
    SG_INT(0x44) = y;
    if (SG_BYTE(0xAC)) {
        /* dragging on the minimap */
        int pt[2] = {x, y}, map[2];
        FUN_004c6690_ScreenToMinimap(self, pt, map);
        return;
    }
    if (SG_BYTE(0xAB)) {
        /* both buttons: vertical movement zooms, the cursor stays in the centre */
        POINT p = {0, y};
        ClientToScreen(g_hMainWnd, &p);
        int d = p.y - SG_INT(0xA4);
        if (d > 0) {
            FUN_004ca7c0_Zoom(self, d / 4);
            SetCursorPos(SG_INT(0xA0), SG_INT(0xA4));
        }
        if (d < 0) {
            FUN_004ca6c0_Zoom(self, -(d / 4));
            SetCursorPos(SG_INT(0xA0), SG_INT(0xA4));
        }
        return;
    }
    if (SG_BYTE(0xA8)) {
        /* left button held: the selection frame */
        if (Within4(x, SG_INT(0x90)) && Within4(y, SG_INT(0x94)))
            return;
        if (x < SG_INT(0xBC))
            x = SG_INT(0xBC);
        g_selRect.left   = SG_INT(0x90);
        g_selRect.bottom = y;
        g_selRect.top    = SG_INT(0x94);
        g_selRect.right  = x;
        if (g_pGfxEngine->GetCursorShape() != 3 && g_pGfxEngine->GetCursorShape() != 6 &&
            g_pGfxEngine->GetCursorShape() != 7 && g_pGfxEngine->GetCursorShape() != 4)
            g_pGfxEngine->DrawRectangle(&g_selRect, IGfxEngine::ConvertRgbToHicol(0xFF, 0xFF, 0xFF));
        int      mapX, mapY;
        unsigned from = MapPointAt(SG_INT(0x90), SG_INT(0x94), mapX, mapY);
        unsigned to   = MapPointAt(x, y, mapX, mapY);
        FUN_004c65c0_SendOrder(self, 0x1DF, to, from, g_localPlayer, 0, 0);
        return;
    }
    if (SG_BYTE(0xA9)) {
        /* right button held: drag scrolling, the cursor is kept in the centre */
        if (g_cfgBorderScroll && g_cfgFullscreen)
            return;
        if (!SG_BYTE(0xAA)) {
            if (Within4(x, SG_INT(0x98)) && Within4(y, SG_INT(0x9C)))
                return;
            SG_BYTE(0xAA) = 1;
            g_pGfxEngine->FixCursor(true, false);
            POINT p;
            GetCursorPos(&p);
            ScreenToClient(g_hMainWnd, &p);
            SG_INT(0x98) = p.x;
            SG_INT(0x9C) = p.y;
            SG_INT(0xA0) = g_pGfxEngine->GetOutputWidth() / 2;
            SG_INT(0xA4) = g_pGfxEngine->GetOutputHeight() / 2;
            p.x          = SG_INT(0xA0);
            p.y          = SG_INT(0xA4);
            ClientToScreen(g_hMainWnd, &p);
            SetCursorPos(p.x, p.y);
            return;
        }
        int dx = x - SG_INT(0xA0), dy = y - SG_INT(0xA4);
        int w = g_pGfxEngine->GetOutputWidth(), h = g_pGfxEngine->GetOutputHeight();
        if (x > w || y > h) {
            /* bug of the original kept: the centre is given in client coordinates without
               ClientToScreen, so in a window the cursor lands off the window centre */
            SetCursorPos(w / 2, h / 2);
            return;
        }
        SG_INT(0x34) += dx;
        SG_INT(0x38) += dy;
        FUN_004ca8c0_UpdateView(self);
        if (x != SG_INT(0xA0) || y != SG_INT(0xA4)) {
            POINT p = {SG_INT(0xA0), SG_INT(0xA4)};
            ClientToScreen(g_hMainWnd, &p);
            SetCursorPos(p.x, p.y);
        }
        return;
    }
    /* no button: the scroll direction at the screen border */
    SG_INT(0xB4) = 0;
    SG_INT(0xB8) = 0;
    if (x == 0)
        SG_INT(0xB4) = 1;
    else if (x == SG_INT(0xC4) - 1)
        SG_INT(0xB4) = 2;
    if (y == 0)
        SG_INT(0xB8) = 3;
    else if (y == SG_INT(0xC8) - 1)
        SG_INT(0xB8) = 4;
}

/* 0x09: right button down; returns false when the click went to the minimap */
static bool OnRightDown(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    if (SG_BYTE(0x1E))
        return true;
    int pt[2] = {(int)(ev->lParam & 0xFFFF), (int)(ev->lParam >> 16)}, map[2];
    if (FUN_004c6690_ScreenToMinimap(self, pt, map)) {
        /* order to the minimap position */
        int scale = SG_INT(0x3C) >> 16, k = SG_INT(0x28) * scale;
        int mx = (int)((unsigned)(map[0] * k) / 160) / scale;
        int my = (int)((unsigned)(map[1] * k) / 160) / scale;
        if (!(mx > 0 && my > 0))
            mx = my = 0;
        FUN_004c65c0_SendOrder(self, 0x1E0, ev->wParam, (unsigned)(my & 0xFFFF) << 16 | (mx & 0xFFFF), g_localPlayer, 0, 0);
        /* bug of the original kept: handled, but reported as not handled */
        return false;
    }
    SG_BYTE(0xA9) = 1;
    if (SG_BYTE(0xA8)) {
        /* left button held too: scroll mode with a fixed cursor in the screen centre */
        g_selRect.top = g_selRect.right = g_selRect.bottom = g_selRect.left = 0;
        g_pGfxEngine->FixCursor(true, true);
        SG_INT(0x90) = pt[0];
        SG_INT(0x94) = pt[1];
        SG_INT(0xA0) = g_pGfxEngine->GetOutputWidth() / 2;
        SG_INT(0xA4) = g_pGfxEngine->GetOutputHeight() / 2;
        ClientToScreen(g_hMainWnd, (POINT *)(me + 0xA0));
        SetCursorPos(SG_INT(0xA0), SG_INT(0xA4));
        SG_BYTE(0xAB) = 1;
        return true;
    }
    SetCapture(g_hMainWnd);
    if (SG_BYTE(0x1F))
        GuiInput(me, false);
    SG_INT(0x98) = ev->lParam & 0xFFFF;
    SG_INT(0x9C) = ev->lParam >> 16;
    return true;
}

/* 0x0E: mouse wheel; wParam = delta << 16 | key flags. Five zoom steps per notch */
static void OnWheel(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    if (SG_BYTE(0x1E))
        return;
    int16_t delta = (int16_t)(ev->wParam >> 16);
    /* bug of the original kept: the shift flag (4) is tested, but both branches do the same */
    if (delta > 0)
        FUN_004ca6c0_Zoom(self, delta / 120 * 5);
    else
        FUN_004ca7c0_Zoom(self, -delta / 120 * 5);
}

/* 0x0A: right button up: an order to the map point where the button was pressed */
static void OnRightUp(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    if (SG_BYTE(0x1E) || !SG_BYTE(0xA9))
        return;
    SG_BYTE(0xA9) = 0;
    SG_BYTE(0xA8) = 0;
    if (SG_BYTE(0xAB)) {
        EndCentreScroll(me);
        return;
    }
    ReleaseCapture();
    if (!SG_BYTE(0x1F))
        GuiInput(me, true);
    if (SG_BYTE(0xAA)) {
        /* end of drag scrolling: the cursor goes back to where it was */
        SG_BYTE(0xAA) = 0;
        g_pGfxEngine->FixCursor(false, false);
        ClientToScreen(g_hMainWnd, (POINT *)(me + 0x98));
        SetCursorPos(SG_INT(0x98), SG_INT(0x9C));
        return;
    }
    int mapX, mapY;
    if (g_pGfxEngine->GetClosestMapPoint(SG_INT(0x98), SG_INT(0x9C), mapX, mapY) < 0 || mapX <= 0 || mapY <= 0)
        mapX = mapY = 0;
    unsigned flags = ev->wParam;
    if (flags == 0x18)
        flags = 0x10;
    FUN_004c65c0_SendOrder(self, 0x1E0, flags, (unsigned)(mapY & 0xFFFF) << 16 | (mapX & 0xFFFF), g_localPlayer, 0, 0);
}

#define FUN_004cb080_SaveGame ((void (CC_CDECL *)(int, int, int))0x004CB080)

/* 0x28: save the game (cursor shape 4 while saving), then tell the GUI */
static void OnSave()
{
    int shape = g_pGfxEngine->GetCursorShape();
    g_pGfxEngine->SetCursorShape(true, 4);
    FUN_004cb080_SaveGame(GS_INT(0x290), GS_INT(0x2B4), 0);
    g_pGfxEngine->SetCursorShape(true, shape);
    S4R_SendCommand(0x26C, 0, 0x007B65F0);
}

#define FUN_004c6ce0_ClosePanels   ((void (CC_THISCALL *)(CStateGame *))0x004C6CE0)
#define FUN_004c7230               ((void (CC_THISCALL *)(CStateGame *))0x004C7230)
#define FUN_004ecbc0               ((bool (CC_CDECL *)(unsigned))0x004ECBC0)
#define FUN_004f63b0               ((void (CC_CDECL *)(int))0x004F63B0)
#define FUN_004f6470               ((void (CC_CDECL *)(void))0x004F6470)
/* the game session sends a CEvn_Logic to the players in the mask (bit n = player n + 1) */
#define FUN_0057ca90_SessionSendTo ((bool (CC_THISCALL *)(void *, CEvn_Event *, uint8_t mask))0x0057CA90)

/* panel commands 0x26b (open) / 0x26c (refresh) with a pointer to the panel's data in this object */
static void PanelMessage(char *me, unsigned type, int dataOffset) { S4R_SendCommand(type, 0, (unsigned)(uintptr_t)(me + dataOffset)); }

/* 0x1F: a setting of the panel at +0xe4 changed; wParam = which, lParam = value */
static void OnPanelSetting(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    switch (ev->wParam) {
    case 0:
        SG_INT(0xF0) = ev->lParam;
        break;
    case 1:
        SG_INT(0xF8) = ev->lParam;
        if (ev->lParam != 0)
            SG_INT(0xF0) = 0;
        break;
    case 2:
        SG_INT(0x100) = ev->lParam;
        break;
    case 3:
        SG_INT(0x108) = ev->lParam;
        break;
    case 4:
        if (!FUN_004ecbc0(ev->lParam)) {
            FUN_004c66f0(self);
            PanelMessage(me, 0x26B, 0xE4);
            return;
        }
        SG_INT(0xE8) = ev->lParam;
        break;
    }
    FUN_004c6ce0_ClosePanels(self);
    S4R_SendCommand(0x11);
    FUN_004c66f0(self);
    PanelMessage(me, 0x26B, 0xE4);
}

#define g_chatMask GAME_VAR(int, 0x007B8C70) /* the players the chat goes to, bit n = player n + 1 */

/* 0x24: choose the chat recipients; wParam 1 = own team, 2 = enemies, else everybody human */
static void OnChatRecipients(CStateGame *self, const CEvn_Event *ev)
{
    char *me     = (char *)self;
    int   mask   = 0;
    int   myTeam = g_playerTeam(g_localPlayer);
    for (int p = 1; p <= g_playerCount; p++) {
        if (g_localPlayer == p || g_players[p].type == 2 || g_players[p].type == 3)
            continue;
        bool to;
        switch (ev->wParam) {
        case 1: to = g_playerTeam(p) == myTeam; break;
        case 2: to = g_playerTeam(p) != myTeam; break;
        default: to = true; break;
        }
        mask |= to ? 1 << (p - 1) : 0;
    }
    g_chatMask = mask;
    FUN_004c66f0(self);
    PanelMessage(me, 0x26B, 0x148);
}

/* the cheat code table (object at *0x629bcc) and its "enabled" override (-1 = ask the table) */
#define g_pCheats       GAME_VAR(void *, 0x00629BCC)
#define g_cheatsAllowed GAME_VAR(int, 0x00629BC0)
#define FUN_00583a10    ((bool (CC_THISCALL *)(void *))0x00583A10)
/* takes the std::string by value and destroys it */
struct MsvcStringPod { char allocator; char *ptr; unsigned len, res; };
#define FUN_004c70d0_CheatCommand ((void (CC_THISCALL *)(CStateGame *, MsvcStringPod))0x004C70D0)

static void SendChat(const MsvcString *text)
{
    /* bug of the original kept: the text is copied with strcpy into a fixed stack buffer */
    char buf[0x764];
    strcpy(buf, text->CStr());
    unsigned   len = (unsigned)strlen(buf) + 1;
    CEvn_Logic ev(0xFA5, 0, (uint8_t)g_localPlayer);
    ev.logic18 = (unsigned)(uintptr_t)buf;
    ev.logic1c = (uint16_t)len;
    FUN_0057ca90_SessionSendTo(g_pNetGame, &ev, (uint8_t)(1 << (g_localPlayer - 1) | g_chatMask));
}

/* 0x26: a line typed into the chat; wParam = std::string *. Lines starting with '!' are cheats */
static void OnChatText(CStateGame *self, const CEvn_Event *ev)
{
    char             *me  = (char *)self;
    const MsvcString *str = (const MsvcString *)(uintptr_t)ev->wParam;
    if (!str || str->len == 0) {
        /* bug of the original kept: an empty line is sent as chat, and a NULL string crashes here */
        SendChat(str);
        return;
    }
    const char *text = str->CStr();
    if (!text || text[0] != '!') {
        SendChat(str);
        return;
    }
    if (((bool (CC_THISCALL *)(void *, const char *))VFUNC(g_pCheats, 1))(g_pCheats, text)) {
        /* a cheat code of the table */
        bool allowed = g_cheatsAllowed >= 0 ? g_cheatsAllowed > 0
                                            : ((uint8_t (CC_THISCALL *)(void *))VFUNC(g_pCheats, 6))(g_pCheats) != 0;
        if (allowed &&
            ((bool (CC_THISCALL *)(void *, void *))VFUNC(g_pCheats, 2))(g_pCheats, g_gameSettings + (g_localPlayer + 0x37) * 16) &&
            !FUN_00583a10(me + 0x20)) {
            FUN_004c65c0_SendOrder(self, 0x1E8, 0, 0, g_localPlayer, 0, 0);
            return;
        }
        SG_BYTE(0xDA) = 0;
        FUN_004f5b10_ShowText((const char *)0x0065238C /* "Cheats deactivated!" */, 9, 0, 0, 0);
        return;
    }
    if (SG_BYTE(0x84)) {
        SendChat(str);
        return;
    }
    if (strcmp(text, "!incubation2") == 0) {
        if (SG_BYTE(0xDA)) {
            SG_BYTE(0xDA) = 0;
            FUN_004f5b10_ShowText((const char *)0x0065238C /* "Cheats deactivated!" */, 9, 0, 0, 0);
        } else {
            SG_BYTE(0xDA) = 1;
            FUN_004f5b10_ShowText((const char *)0x00652378 /* "Cheats activated!" */, 9, 0, 0, 0);
        }
        return;
    }
    if (!SG_BYTE(0xDA))
        return;
    MsvcStringPod copy = {str->allocator, NULL, 0, 0};
    MSVCP60_AssignStr((MsvcString *)&copy, str, 0, MSVCP60_npos);
    FUN_004c70d0_CheatCommand(self, copy);
}

/* 0x25: leave the chat: the event itself goes to all other players as 0xfa4 */
static void OnChatLeave(CEvn_Event *ev)
{
    CEvn_Logic *lev = (CEvn_Logic *)ev;
    lev->type       = 0xFA4;
    lev->player     = (uint8_t)g_localPlayer;
    FUN_0057ca90_SessionSendTo(g_pNetGame, lev, (uint8_t)~(1 << (g_localPlayer - 1)));
}

/* an event with the "handled" flag set, as some cases send it */
static void SendHandled(unsigned type)
{
    CEvn_Event ev(type, 0, 0);
    ev.handled = 1;
    g_pEventEngine->SendAMessage(ev);
}

/* a CEvn_Logic of the local player through the event engine */
static void SendLogic(unsigned type, unsigned wParam, unsigned lParam = 0)
{
    CEvn_Logic ev(type, wParam, (uint8_t)g_localPlayer);
    ev.lParam = lParam;
    g_pEventEngine->SendAMessage(ev);
}

/* the start position of the local player */
static void SendGoHome() { S4R_SendCommand(0x13, (unsigned)g_players[g_localPlayer].f04, (unsigned)g_players[g_localPlayer].f00); }

#define FUN_004c6530_TogglePause ((void (CC_THISCALL *)(CStateGame *))0x004C6530)
#define FUN_004f6240             ((void (CC_CDECL *)(void))0x004F6240)
#define FUN_004c7520             ((bool (CC_THISCALL *)(void *))0x004C7520)
#define FUN_004bf870_ApplyGfxMode ((void (CC_CDECL *)(void))0x004BF870)
#define FUN_0057a2e0_CurrentTick ((int (CC_THISCALL *)(void *))0x0057A2E0)
#define g_gameSpeed              GAME_VAR(int, 0x00652250)
#define g_pGameClock             GAME_VAR(void *, 0x00A32A04)

/* 0x0D: a character typed */
static bool OnChar(CStateGame *self, const CEvn_Event *ev)
{
    switch (ev->wParam) {
    case 'H':
    case 'h':
        SendGoHome();
        return true;
    case 'P':
    case 'p':
        FUN_004c6530_TogglePause(self);
        return true;
    case ' ':
        FUN_004f6240();
        return true;
    }
    return false;
}

/* the end of many key cases (and case 0x14): Tab without modifiers, else not handled */
static bool TabOrUnhandled(const CEvn_Event *ev)
{
    if (ev->wParam != VK_TAB || ev->lParam != 0)
        return false;
    S4R_SendCommand(0x6B);
    return true;
}

/* F2, F3, F4: graphics mode 1, 2, 3 */
static bool SetGfxMode(CStateGame *self, int mode)
{
    char *me = (char *)self;
    if (SG_BYTE(0xA8) || SG_BYTE(0xA9))
        return false;
    if (!FUN_004ecbc0(mode) || g_cfgGfxMode == mode)
        return true;
    g_cfgGfxMode = mode;
    FUN_004bf870_ApplyGfxMode();
    SendHandled(0x11);
    FUN_004c66f0(self);
    PanelMessage(me, 0x26B, 0xE4);
    return true;
}

/* 0x0B: key down; wParam = virtual key, lParam = modifier flags (4 = shift, 8 = ctrl) */
static bool OnKeyDown(CStateGame *self, const CEvn_Event *ev)
{
    char    *me   = (char *)self;
    unsigned key  = ev->wParam;
    int      step = g_cfgScrollStep;
    switch (key) {
    case VK_PAUSE:
        FUN_004c6530_TogglePause(self);
        return true;
    case VK_F12:
        SG_BYTE(0x1C) = 1; /* catch up with the session */
        return true;
    case VK_LEFT:
    case VK_RIGHT:
    case VK_UP:
    case VK_DOWN:
        /* six scroll steps */
        for (int i = 0; i < 6; i++) {
            step = g_cfgScrollStep;
            if (key == VK_LEFT)
                SG_INT(0x34) -= step;
            else if (key == VK_RIGHT)
                SG_INT(0x34) += step;
            else if (key == VK_UP)
                SG_INT(0x38) -= step;
            else
                SG_INT(0x38) += step;
        }
        FUN_004ca8c0_UpdateView(self);
        return TabOrUnhandled(ev);
    case VK_BACK:
        FUN_004c65c0_SendOrder(self, 0x19F, (ev->lParam >> 2 & 1) != 0, 0, g_localPlayer, 0, 0);
        return TabOrUnhandled(ev);
    case VK_DELETE:
        /* with cheats on: ctrl+Delete ends the game */
        if (!SG_BYTE(0xDA))
            return TabOrUnhandled(ev);
        if (ev->lParam & 8)
            S4R_SendCommand(0x17);
        return true;
    case VK_NUMPAD1:
    case VK_NUMPAD2:
    case VK_NUMPAD3:
    case VK_NUMPAD4:
    case VK_NUMPAD5:
    case VK_NUMPAD6:
        /* game speed; above 3 only with cheats, never in game type 2 */
        if (g_gameSettings && GS_INT(0x290) != 2 && (SG_BYTE(0xDA) || key <= VK_NUMPAD3))
            g_gameSpeed = (int)key - 0x60;
        return TabOrUnhandled(ev);
    case VK_HOME:
        SendGoHome();
        return true;
    case VK_PRIOR:
    case VK_SUBTRACT:
        FUN_004ca6c0_Zoom(self, 5);
        return TabOrUnhandled(ev);
    case VK_NEXT:
    case VK_ADD:
        FUN_004ca7c0_Zoom(self, 5);
        return TabOrUnhandled(ev);
    case VK_TAB:
        if (ev->lParam != 0)
            return TabOrUnhandled(ev);
        S4R_SendCommand(0x6B, 1);
        return true;
    case 'S':
        /* ctrl+S: quick save */
        if (!g_pGameClock || !FUN_004c7520(g_pGameClock) || !(ev->lParam & 8))
            return TabOrUnhandled(ev);
        if (SG_BYTE(0x84))
            SG_BYTE(0xE0) = 1; /* sent by CStateGame::Run with the next tick */
        else
            S4R_SendCommand(0x29, 1);
        return true;
    case VK_F2:
        return SetGfxMode(self, 1);
    case VK_F3:
        return SetGfxMode(self, 2);
    case VK_F4:
        return SetGfxMode(self, 3);
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9': {
        /* settler groups: ctrl = define, twice within 6 ticks = jump there, else select */
        if (SG_BYTE(0xD8))
            return false;
        unsigned group = key == '0' ? 10 : key - '0';
        if (ev->lParam & 8) {
            SendLogic(0x1D6, group);
            return true;
        }
        if ((ev->lParam & 0x1C) == 0 && (unsigned)SG_INT(0xCC) == group &&
            SG_INT(0xD0) > FUN_0057a2e0_CurrentTick(NetSession()) - 6) {
            SendLogic(0x1D9, group);
            return true;
        }
        SendLogic(0x1D8, group, ev->lParam >> 2 & 1);
        SG_INT(0xCC) = (int)group;
        SG_INT(0xD0) = FUN_0057a2e0_CurrentTick(NetSession());
        return true;
    }
    }
    return TabOrUnhandled(ev);
}

/* ------------------------------------------------------------------------ */
/* events of the game session                                                */
/* ------------------------------------------------------------------------ */

#define BBSupportTracePrintF          ((void (CC_CDECL *)(unsigned, const char *, ...))IAT_PTR(0x005C1064))
#define BBSupportIsDevelopmentMachine ((bool (CC_STDCALL *)(void))IAT_PTR(0x005C1048))
#define FUN_004f69b0_Trace            ((void (CC_CDECL *)(const char *, ...))0x004F69B0)
#define FUN_004f0720                  ((void (CC_THISCALL *)(void *, unsigned, int))0x004F0720)
#define FUN_004f0710                  ((void (CC_THISCALL *)(void *))0x004F0710)
#define FUN_00476cf0                  ((void (CC_THISCALL *)(void *, unsigned))0x00476CF0)
#define FUN_00579ab0_DropPlayer       ((void (CC_THISCALL *)(void *, int))0x00579AB0)
#define FUN_0057b360_IsLocalAddress   ((uint8_t (CC_THISCALL *)(void *, unsigned))0x0057B360)
#define FUN_004ca690_AddressText      ((MsvcString * (CC_THISCALL *)(void *, MsvcString *, unsigned))0x004CA690)
#define FUN_004f5a80_ShowChat         ((void (CC_CDECL *)(const char *, unsigned color))0x004F5A80)
#define FUN_004f5c40_ShowMessage4     ((void (CC_CDECL *)(int textId, unsigned color, int, int))0x004F5C40)
#define g_desyncTimeRandom            GAME_VAR(DWORD, 0x007B65E8)
#define g_desyncTimeUpdate            GAME_VAR(DWORD, 0x007B65EC)

/* both sides still in the game? (the sender of the event and the local player) */
static bool BothActive(const CEvn_Event *ev)
{
    return g_players[((const CEvn_Logic *)ev)->player].active && g_players[g_localPlayer].active;
}

/* 0xFA3 / 0xFA6: a checksum of another player; the first one seen is kept, a different one later
   means the game is out of sync: message, trace, dump of the trace rings */
static void CheckSync(unsigned *kept, const CEvn_Event *ev, DWORD *time, const char *trace)
{
    if (*kept == 0) {
        *kept = ev->wParam;
        return;
    }
    if (ev->wParam == *kept)
        return;
    *time = timeGetTime();
    FUN_004f5b10_ShowText((const char *)0x00652350 /* "DESYNC: Game not synchronized anymore!" */, 0, 0, 0, 1);
    BBSupportTracePrintF(3, trace);
    if (BBSupportIsDevelopmentMachine()) {
        FUN_004f0720(GAME_VAR(void *, 0x0065D588), 0x80000001, 0);
        FUN_004f0720(GAME_VAR(void *, 0x0065D58C), 0x80000001, 0);
    }
    FUN_004f0710(GAME_VAR(void *, 0x0065D588));
    FUN_004f0710(GAME_VAR(void *, 0x0065D58C));
    FUN_00476cf0(GAME_VAR(void *, 0x00A32A2C), 0x80000003);
}

/* 0xFA5: a chat line of another player: "[team] name: text" */
static void OnChatReceived(const CEvn_Event *ev)
{
    const CEvn_Logic *lev = (const CEvn_Logic *)ev;
    /* bug of the original: the prefix is not terminated before its strlen, so the original's limit
       of the text depended on stack contents; the buffer is zeroed here, giving the intended limit */
    char buf[0x284] = {0};
    buf[0] = '[';
    buf[1] = (char)('0' + g_playerTeam(lev->player));
    buf[2] = ']';
    buf[3] = ' ';
    MsvcWString name;
    FUN_004a4410_GetPlayerName(&name, lev->player);
    size_t n = crt_wcstombs(buf + 4, name.CStr(), 0xA0) + 4;
    name.Free();
    if (n == (size_t)-1) /* bug of the original kept: checked after adding 4, so it never matches */
        FUN_004f5b10_ShowText((const char *)(uintptr_t)lev->logic18, g_players[lev->player].color, 0, 0, 0);
    buf[n++] = ':';
    buf[n++] = ' ';
    char  *text  = (char *)(uintptr_t)lev->logic18;
    size_t limit = 0x200 - strlen(buf);
    if (strlen(text) > limit)
        text[limit] = 0;
    strcpy(buf + n, text);
    FUN_004f5a80_ShowChat(buf, g_players[lev->player].color);
}

/* 0xFA9: the address of a player (wParam) is lParam; on a change every remote human player whose
   address is not local is dropped */
static void OnPlayerAddress(const CEvn_Event *ev)
{
    int *known = (int *)(g_gameSettings + 0x1F4) + ev->wParam;
    if (*known == -1) {
        *known = (int)ev->lParam;
        return;
    }
    if ((unsigned)*known == ev->lParam)
        return;
    for (int i = 0; i < 8; i++) {
        if (GS_INT(0x5C + 4 * i) != 1)
            continue;
        unsigned ip  = (unsigned)GS_INT(0xA4 + 4 * i);
        char    *net = (char *)g_pNetGame;
        bool     local = net[0x0C] ? FUN_0057b360_IsLocalAddress(*(void **)(net + 8), ip) != 0 : ip == 0x0100007F;
        if (local)
            continue;
        MsvcString text;
        FUN_004ca690_AddressText(g_pNetGame, &text, (unsigned)GS_INT(0xA4 + 4 * i));
        FUN_004f69b0_Trace((const char *)0x0065229C /* "Connectionloss: Removing Player index%i, with ip %s" */, i, text.CStr());
        text.Free();
        FUN_00579ab0_DropPlayer(NetSession(), GS_INT(0xA4 + 4 * i));
    }
}

#define g_saveTime              GAME_VAR(int, 0x007B75BC)
#define g_saveName              (*(MsvcString *)0x007B65FC)
#define g_pFileNames            GAME_VAR(void *, 0x0065D6D0)
#define crt_Xlen                ((void (CC_CDECL *)(void))IAT_PTR(0x005C1560))
#define MSVCP60_StrConcat       ((MsvcString * (CC_CDECL *)(MsvcString *, const MsvcString *, const char *))IAT_PTR(0x005C14C0))
#define MSVCP60_Grow            ((bool (CC_THISCALL *)(MsvcString *, unsigned, bool))IAT_PTR(0x005C154C))
#define MSVCP60_Eos             ((void (CC_THISCALL *)(MsvcString *, unsigned))IAT_PTR(0x005C1548))
#define GT_TICK()               (*GAME_VAR(int *, 0x00A326C0)) /* the current tick, first field of g_pGameType */
#define FUN_004e5d10_WriteSave  ((bool (CC_CDECL *)(MsvcString *))0x004E5D10)

/* 0x29 / 0xFA8: save the game; wParam 1 = quick save. Multiplayer quick saves are named after the
   map, single player ones "QuickSave.exe"; other saves use the name in 0x7b65fc */
static void OnSaveGame(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    {
        long long t = (unsigned)*(int *)((char *)g_pGameClock + 0x20);
        int       v;
        __asm__ volatile("fildll %[t]\n\t"
                         "fmuls  %[k]\n\t"
                         "calll  *%[ftol]\n\t"
                         : "=a"(v)
                         : [t] "m"(t), [k] "m"(*(const float *)0x005D6548), [ftol] "m"(kFtol)
                         : "edx", "ecx", "st", "memory");
        g_saveTime = v;
    }
    int shape = g_pGfxEngine->GetCursorShape();
    g_pGfxEngine->SetCursorShape(true, 4);
    MsvcString name;
    name.InitEmpty();
    if (ev->wParam == 1) {
        if (SG_BYTE(0x84)) {
            char buf[0x400];
            strcpy(buf, ((const MsvcString *)(g_gameSettings + 0x10))->CStr());
            /* bug of the original kept: for a map name shorter than ".MAP" this points before buf */
            crt_mbsupr((unsigned char *)buf + strlen(buf) - strlen(".MAP"));
            if (unsigned char *ext = crt_mbsstr((unsigned char *)buf, (const unsigned char *)0x00652828 /* ".MAP" */))
                *ext = 0;
            MsvcString path;
            path.InitEmpty();
            path.Assign(buf);
            ((void (CC_THISCALL *)(void *, MsvcString *))VFUNC(g_pFileNames, 13))(g_pFileNames, &path);
            strcpy(buf, path.CStr());
            /* the part after the last '\' */
            const char *file = buf;
            if (unsigned char *p = crt_mbsstr((unsigned char *)buf, (const unsigned char *)0x00652298 /* "\\" */)) {
                for (;;) {
                    p++;
                    if (*p == 0) {
                        file = buf;
                        break;
                    }
                    file = (const char *)p;
                    p    = crt_mbsstr(p, (const unsigned char *)0x00652298);
                    if (!p)
                        break;
                }
            }
            name.Assign(file);
            /* name += ".exe", as VC6 inlines it */
            const char *exe = (const char *)0x005D9090;
            unsigned    add = (unsigned)strlen(exe);
            if (MSVCP60_npos - name.len <= add)
                crt_Xlen();
            if (add) {
                unsigned len = name.len + add;
                if (MSVCP60_Grow(&name, len, false)) {
                    memcpy(name.ptr + name.len, exe, add);
                    MSVCP60_Eos(&name, len);
                }
            }
            path.Free();
        } else {
            name.Assign((const char *)0x005D9098 /* "QuickSave.exe" */);
        }
    } else {
        MsvcString full;
        MSVCP60_StrConcat(&full, &g_saveName, (const char *)0x005D9090 /* ".exe" */);
        name.Assign(full);
        full.Free();
    }
    g_pGuiEngine->SelectControl(0, 0x263, true);
    g_pGuiEngine->SelectControl(8, 0x3A0, true);
    FUN_004f69b0_Trace((const char *)0x00652280 /* "StateGameII: Saving %s" */, name.CStr());
    if (!FUN_004e5d10_WriteSave(&name)) {
        FUN_004f5bb0_ShowMessage(0x9E4, 0, 1);
    } else {
        SG_INT(0xDC) = GT_TICK();
        FUN_004f5bb0_ShowMessage(0x7A5, 0, 1);
    }
    FUN_004cb080_SaveGame(GS_INT(0x290), GS_INT(0x2B4), 0);
    S4R_SendCommand(0x26B, 0, 0x007B65F0);
    g_pGfxEngine->SetCursorShape(true, shape);
    SG_INT(0x04) = (int)timeGetTime() + 0x47;
    name.Free();
}

/* ------------------------------------------------------------------------ */
/* CStateGame::HandleEvent                                                   */
/* ------------------------------------------------------------------------ */

#define FUN_004caa30         ((void (CC_THISCALL *)(CStateGame *, unsigned, unsigned))0x004CAA30)
#define FUN_004ca9f0_OnClose ((void (CC_THISCALL *)(CStateGame *))0x004CA9F0)

/* the GUI controller at +0xb0 handles the event types of its range; vfunc 1 = HandleEvent */
static void ToGuiController(CStateGame *self, const CEvn_Event *ev, unsigned line, const char *msg)
{
    void *ctl = *(void **)((char *)self + 0xB0);
    if (!((bool (CC_THISCALL *)(void *, const CEvn_Event *))VFUNC(ctl, 1))(ctl, ev) &&
        BBSupportDbgReport(1, (const char *)0x00652408 /* source file of StateGameII.cpp */, line, msg) == 1)
        __debugbreak();
}

/* most cases are handled (true); false lets the state handler pass the event on */
bool CStateGame::HandleEvent(const CEvn_Event *cev)
{
    /* some cases change the event they get (as the original does) */
    CEvn_Event *ev = const_cast<CEvn_Event *>(cev);
    char       *me = (char *)this;
    unsigned    type = ev->type;
    if (type > 0x190 && type < 0x1E9) {
        ToGuiController(this, ev, 0x113, (const char *)0x00652450 /* "Internal error (L1)- aborting! ..." */);
        return true;
    }
    if (type > 0x1388 && type < 0x13BD) {
        ToGuiController(this, ev, 0x12C, (const char *)0x006523AC /* "Internal error (L2)- aborting! ..." */);
        return true;
    }
    switch (type) {
    case 0x03:
        FUN_004ca9f0_OnClose(this);
        return false;
    case 0x05: OnMouseMove(this, ev); return true;
    case 0x07: OnLeftDown(this, ev); return true;
    case 0x08: OnLeftUp(this, ev); return true;
    case 0x09: return OnRightDown(this, ev);
    case 0x0A: OnRightUp(this, ev); return true;
    case 0x0B: return OnKeyDown(this, ev);
    case 0x0D: return OnChar(this, ev);
    case 0x0E: OnWheel(this, ev); return true;
    case 0x12: OnZoom(this, ev); return true;
    case 0x13:
        FUN_004caa30(this, ev->lParam, ev->wParam);
        return true;
    case 0x14: return TabOrUnhandled(ev);
    case 0x17:
        EndRequested() = 1; /* CStateGame::Run ends the game with the next tick */
        return true;
    case 0x1A:
        FUN_004c66f0(this);
        PanelMessage(me, 0x26C, 0xE4);
        return true;
    case 0x1B: PanelMessage(me, 0x26C, 0x110); return true;
    case 0x1C: PanelMessage(me, 0x26C, 0x128); return true;
    case 0x1D: PanelMessage(me, 0x26C, 0x13C); return true;
    case 0x1E: PanelMessage(me, 0x26C, 0x148); return true;
    case 0x1F: OnPanelSetting(this, ev); return true;
    case 0x20:
        FUN_004c6ce0_ClosePanels(this);
        FUN_004c7230(this);
        return true;
    case 0x21: FUN_004c6ce0_ClosePanels(this); return true;
    case 0x22:
        FUN_004c6ce0_ClosePanels(this);
        FUN_004f63b0(SG_INT(0x144));
        FUN_004f6470();
        return true;
    case 0x23:
        FUN_004c6ce0_ClosePanels(this);
        FUN_004c66f0(this);
        PanelMessage(me, 0x26B, 0x148);
        return true;
    case 0x24: OnChatRecipients(this, ev); return true;
    case 0x25: OnChatLeave(ev); return true;
    case 0x26: OnChatText(this, ev); return true;
    case 0x28: OnSave(); return true;
    case 0x29: OnSaveGame(this, ev); return true;
    case 0x2A: return true;
    case 0x37: OnGameResult(this, ev); return true;
    case 0x38: OnPlayerLeft(ev); return true;
    case 0x39: OnAITakesOver(this, ev); return true;
    case 0x6A:
        FUN_004f0b70(ev->wParam);
        return true;
    case 0x6E:
        if (ev->wParam == 0)
            FUN_004f5c40_ShowMessage4(0x8CC, 0, 1, 1);
        return true;
    case 0xFA2:
        FUN_00579ab0_DropPlayer(NetSession(), g_players[((CEvn_Logic *)ev)->player].f08);
        return true;
    case 0xFA3:
        if (BothActive(ev))
            CheckSync((unsigned *)&Field10(), ev, &g_desyncTimeRandom,
                      (const char *)0x00652310 /* "DESYNC: ... (random check failed)!" */);
        return true;
    case 0xFA5: OnChatReceived(ev); return true;
    case 0xFA6:
        if (BothActive(ev) && SendSync())
            CheckSync((unsigned *)&Field18(), ev, &g_desyncTimeUpdate,
                      (const char *)0x006522D0 /* "DESYNC: ... (update check failed)!" */);
        return true;
    case 0xFA7:
        /* the session moves the frame time */
        NextFrameTime() += ev->wParam;
        FUN_004f69b0_Trace((const char *)0x00652254 /* "StateGame: Time adjusted from network! %d" */, ev->wParam);
        return true;
    case 0xFA8: OnSaveGame(this, ev); return true;
    case 0xFA9: OnPlayerAddress(ev); return true;
    }
    return false;
}

bool CC_THISCALL S4R_CStateGame_HandleEvent(CStateGame *self, const CEvn_Event *ev) { return self->CStateGame::HandleEvent(ev); }
