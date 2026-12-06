/*
 * gamerun.cpp - one game tick: CGameRun::Run (0x4E5030)
 *
 * Called by CStateGame::Run (ingame.cpp) for every tick the game session releases. It updates the
 * subsystems in a fixed order; every step first writes an entry to the game's trace ring (the names
 * below are the trace texts of the original). Rebuilt here as well: the camera that follows an object
 * (0x4E4BD0), the play time reminder (0x4CAF90), the eco sector timer (0x49FEE0), the player colours of
 * the minimap step (0x4F0BC0) and the statistics step (CStatistic::Update 0x4BA120 and its three
 * loops). The logic is in logic.cpp, the sound in sound.cpp; AI, tiling, script, animals, the eco
 * sector work (0x4A1190) and the per-player statistics (0x4B9CE0) are still original.
 */
#include "s4.h"

/* trace ring at *0x65D588: int next (negative = off), then 0x800 entries of 0x18 bytes */
struct TraceEntry { const char *format; unsigned a, b, c; unsigned pad[2]; };
struct TraceRing  { int next; unsigned pad; TraceEntry entries[0x800]; };
#define g_pTraceRing   GAME_VAR(TraceRing *, 0x0065D588)

/* 0x41EDD0: the next entry, or NULL when tracing is off */
static TraceEntry *TraceNext()
{
    TraceRing *ring = g_pTraceRing;
    int        i    = ring->next;
    if (i < 0)
        return NULL;
    ring->next = (i + 1) & 0x7FF;
    return &ring->entries[i];
}

/* g_pGameType (0xA326C0): +0 current tick, +0x2c random seed, +0x30 random counter */
#define GT_INT(off) (*(unsigned *)(GAME_VAR(char *, 0x00A326C0) + (off)))

static void Trace(const char *format)
{
    unsigned counter = GT_INT(0x30), seed = GT_INT(0x2C);
    if (TraceEntry *e = TraceNext()) {
        e->format = format;
        e->a      = seed;
        e->b      = counter;
    }
}

#define FUN_0047dd10_Script_Update   ((void (CC_THISCALL *)(void *, unsigned))0x0047DD10)
#define FUN_00415e80_Animal_Update   ((void (CC_THISCALL *)(void *))0x00415E80)

#define g_pLogic      GAME_VAR(CLogic *, 0x00A32A28)
#define g_pAI         GAME_VAR(void *, 0x0065F01C) /* virtual Update = slot 6 */
#define g_pTiling     GAME_VAR(void *, 0x005F916C) /* virtual Update = slot 2 */
#define g_pScript     GAME_VAR(void *, 0x007792A0)
#define g_animals     ((void *)0x0068CDB8)
#define g_ecoSectors  ((void *)0x00779890)
#define g_statistic   ((void *)0x00795938) /* the object copied by CStateGame::OnGameEnd */

#define g_pGameClock  GAME_VAR(char *, 0x00A32A04) /* +0x20: current tick */
#define g_localPlayer GAME_VAR(int, 0x007D2080)
#define g_numPlayers  GAME_VAR(int, 0x007D207C)
#define g_objects     ((char **)0x00738A4C) /* object table, index = object id */
#define g_mapSize     GAME_VAR(int, 0x006829A8)
#define g_mapCells    GAME_VAR(uint32_t *, 0x006829A0) /* a dword per cell, low byte = height */
#define g_pMapVisibility GAME_VAR(void *, 0x0066063C)

static void *const kFtol = (void *)0x005B043E; /* the game's _ftol: st(0) -> eax, truncated, popped */

/* ------------------------------------------------------------------------ */
/* 0x4E4BD0: the camera, once per tick                                       */
/* ------------------------------------------------------------------------ */

/* The view follows an object (id at 0xA18262, its +4 at 0xA18264) while it is valid and on a visible
   cell, moving with it from cell to cell; otherwise it stays on the cell at 0xA1826C / 0xA18270.
   A cell (x, y) is at view position X = (x - y/2) * W - 87 - W/24 * 40, Y = y * W/2 - W/24 * 10 - 95
   (W = 0x66177C) minus the render height of the cell. The x87 code is written out as the original's,
   instruction by instruction (fsubp st(1) / st(2) as bytes, since assemblers disagree on their AT&T
   names), so that the rounding is the same. */
#define g_followId    GAME_VAR(uint16_t, 0x00A18262)
#define g_followTag   GAME_VAR(int, 0x00A18264)
#define g_viewCellX   GAME_VAR(int, 0x00A1826C)
#define g_viewCellY   GAME_VAR(int, 0x00A18270)
#define RTDynamicCast ((void *(CC_CDECL *)(void *, long, const void *, const void *, int))0x005B03B0)
#define TD_IEntity       ((const void *)0x00626AD8)
#define TD_IMovingEntity ((const void *)0x00626D00)

#define X87_FSUBP_ST1 ".byte 0xDE, 0xE9\n\t" /* fsubp st(1), st: st(1) = st(1) - st(0), pop */
#define X87_FSUBP_ST2 ".byte 0xDE, 0xEA\n\t" /* fsubp st(2), st */
#define X87_CLOBBERS  "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory"

/* the view position of a cell without height (0x4E4F9F, 0x4E4F2B, 0x4E4E90) */
static void CellToView(const int *x, const int *y, int *vx, int *vy)
{
    __asm__ volatile("fildl  0x0066177C\n\t"
                     "fildl  %[y]\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  0x005DC460\n\t"
                     "fld    %%st(2)\n\t"
                     "fmull  0x005C5D18\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  0x005DC458\n\t" X87_FSUBP_ST1
                     "fsubl  0x005DC450\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vy]\n\t"
                     "fildl  %[x]\n\t"
                     "fxch   %%st(2)\n\t"
                     "fmull  0x005C5D18\n\t" X87_FSUBP_ST2
                     "fxch   %%st(1)\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fsubl  0x005DC440\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  0x005DC448\n\t" X87_FSUBP_ST1
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vx]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [vx] "=m"(*vx), [vy] "=m"(*vy)
                     : [x] "m"(*x), [y] "m"(*y), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

/* the followed object's cell minus its render height h (0x4E4CC2) */
static void ObjectCellToView(const int *x, const int *y, const int *h, int *vx, int *vy)
{
    __asm__ volatile("fildl  0x0066177C\n\t"
                     "fildl  %[y]\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  0x005DC460\n\t"
                     "fld    %%st(2)\n\t"
                     "fmull  0x005C5D18\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  0x005DC458\n\t" X87_FSUBP_ST1
                     "fisubl %[h]\n\t"
                     "fsubl  0x005DC450\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vy]\n\t"
                     "fildl  %[x]\n\t"
                     "fxch   %%st(2)\n\t"
                     "fmull  0x005C5D18\n\t" X87_FSUBP_ST2
                     "fxch   %%st(1)\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  0x005DC448\n\t" X87_FSUBP_ST1
                     "fsubl  0x005DC440\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vx]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [vx] "=m"(*vx), [vy] "=m"(*vy)
                     : [x] "m"(*x), [y] "m"(*y), [h] "m"(*h), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

/* the cell the object moves to, minus its render height h (0x4E4DA7); the terms in another order */
static void TargetCellToView(const int *x, const int *y, const int *h, int *vx, int *vy)
{
    __asm__ volatile("fildl  %[y]\n\t"
                     "fildl  0x0066177C\n\t"
                     "fld    %%st(0)\n\t"
                     "fmull  0x005DC460\n\t"
                     "fildl  %[x]\n\t"
                     "fld    %%st(3)\n\t"
                     "fmull  0x005C5D18\n\t" X87_FSUBP_ST1
                     "fmul   %%st(2), %%st\n\t"
                     "fsubl  0x005DC440\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  0x005DC448\n\t" X87_FSUBP_ST1
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vx]\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  0x005C5D18\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  0x005DC458\n\t" X87_FSUBP_ST1
                     "fsubl  0x005DC450\n\t"
                     "fisubl %[h]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vy]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [vx] "=m"(*vx), [vy] "=m"(*vy)
                     : [x] "m"(*x), [y] "m"(*y), [h] "m"(*h), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

/* (int)(d * (1/255.0) * progress) for both distances (0x4E4E14) */
static void StepTowards(const int *progress, const int *dx, const int *dy, int *sx, int *sy)
{
    __asm__ volatile("fildl  %[p]\n\t"
                     "fildl  %[dx]\n\t"
                     "fmull  0x005DC438\n\t"
                     "fmul   %%st(1), %%st\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[sx]\n\t"
                     "fildl  %[dy]\n\t"
                     "fmull  0x005DC438\n\t"
                     "fmul   %%st(1), %%st\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[sy]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [sx] "=m"(*sx), [sy] "=m"(*sy)
                     : [p] "m"(*progress), [dx] "m"(*dx), [dy] "m"(*dy), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

static int RenderHeightAt(int x, int y)
{
    return g_pGfxEngine->GetRenderHeight((uint8_t)g_mapCells[y * g_mapSize + x]);
}

static void ViewOnStoredCell()
{
    int vx, vy;
    CellToView(&g_viewCellX, &g_viewCellY, &vx, &vy);
    g_pGfxEngine->SetCameraViewPosition(vx, vy);
}

void CC_CDECL S4R_UpdateCamera()
{
    char *obj = g_objects[g_followId];
    int   tag = obj ? *(int *)(obj + 4) : 0;
    if (tag != g_followTag || !obj || !*(int *)(obj + 4)) {
        ViewOnStoredCell();
        return;
    }
    int pos = *(int *)(obj + 0x18); /* x in the low word, y in the high word */
    if ((*(unsigned *)(obj + 0x14) & 0x8000) || !pos) {
        ViewOnStoredCell();
        return;
    }
    char *moving = (char *)RTDynamicCast(obj, 0, TD_IEntity, TD_IMovingEntity, 0);
    int   h      = RenderHeightAt(pos & 0xFFFF, pos >> 16);
    g_viewCellX  = *(int *)(obj + 0x18) & 0xFFFF;
    g_viewCellY  = *(int *)(obj + 0x18) >> 16;
    pos          = *(int *)(obj + 0x18);
    if (!((bool (CC_THISCALL *)(void *, int, int))VFUNC(g_pMapVisibility, 8))(g_pMapVisibility, pos & 0xFFFF, pos >> 16)) {
        /* the cell is not visible: stop following */
        g_viewCellX = *(int *)(obj + 0x18) & 0xFFFF;
        g_viewCellY = *(int *)(obj + 0x18) >> 16;
        g_followId  = 0;
        g_followTag = 0;
        ViewOnStoredCell();
        return;
    }
    int vx = 0, vy = 0;
    /* quirk of the original kept: an object that is no IMovingEntity puts the view at (0, 0) */
    if (moving) {
        pos   = *(int *)(obj + 0x18);
        int x = pos & 0xFFFF, y = pos >> 16;
        ObjectCellToView(&x, &y, &h, &vx, &vy);
        int progress = *(uint8_t *)(moving + 0x45); /* of the step to the next cell, 0-255 */
        if (progress) {
            switch (*(int8_t *)(moving + 0x44)) { /* direction */
            case 0: x--; break;
            case 1: x--; y--; break;
            case 2: y--; break;
            case 3: x++; break;
            case 4: x++; y++; break;
            case 5: y++; break;
            }
            int h2 = RenderHeightAt(x, y);
            int tx, ty;
            TargetCellToView(&x, &y, &h2, &tx, &ty);
            int dx = vx - tx, dy = vy - ty;
            dx = dx < 0 ? -dx : dx;
            dy = dy < 0 ? -dy : dy;
            int sx, sy;
            StepTowards(&progress, &dx, &dy, &sx, &sy);
            vx = vx > tx ? vx - sx : vx + sx;
            vy = vy > ty ? vy - sy : vy + sy;
        }
    }
    g_pGfxEngine->SetCameraViewPosition(vx, vy);
}

/* ------------------------------------------------------------------------ */
/* 0x4CAF90: a reminder message every 1800 s of game time                    */
/* ------------------------------------------------------------------------ */

#define g_lastReminder GAME_VAR(unsigned, 0x007B75BC)
#define FUN_004f5f40_ShowPlayerMessage ((void (CC_CDECL *)(int, int))0x004F5F40)

bool CC_CDECL S4R_CheckPlayTimeReminder()
{
    long long tick = *(unsigned *)(g_pGameClock + 0x20);
    unsigned  sec;
    __asm__ volatile("fildll %[t]\n\t"
                     "fmuls  0x005D6548\n\t" /* 0.071f: seconds per tick */
                     "calll  *%[ftol]\n\t"
                     : "=a"(sec)
                     : [t] "m"(tick), [ftol] "m"(kFtol)
                     : "edx", "ecx", "st", "memory");
    if (g_lastReminder + 1800 < sec) {
        g_lastReminder = sec;
        FUN_004f5f40_ShowPlayerMessage(0x1BD, g_localPlayer);
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* 0x49FEE0: eco sectors, every 32nd tick                                    */
/* ------------------------------------------------------------------------ */

/* 0x4A1190: for each player, bring the vector of settler ids kept at self + 0x1004C + 0x10 * (p - 1)
   (a std::vector<unsigned short>: allocator, first, last, end) to the size the player's value asks for:
   target (0x72CEE8 + 0x10C * (p - 1)) minus the vector's size minus 0x4A1620 (the eco value from the
   building counts, ret 4). Too many: the last ids are sent event 0x1B (wParam 0, lParam 0) and given back
   to their sector (0x49A730). Too few: the sectors of the player (iterator object 0x7D1BF0 + 0x90 * (p - 1),
   reset 0x4B8B70, next 0x4B8B80) hand out a settler each (0x49A7C0, 0x49A7E0), which gets event 0x1B with
   lParam 1 and is appended. */
#define FUN_004261d0_BuildingCount  ((int (CC_THISCALL *)(void *, int, int, int))0x004261D0)
#define g_ecoSectorObjects ((void **)0x007798A4) /* sector objects by id */
#define g_slotIndexTable   GAME_VAR(uint16_t *, 0x00681DFC)

/* the object of an id if it is a valid one (type byte at +0xA is 1), else NULL */
static char *ValidObject(unsigned id)
{
    char *o = g_objects[id];
    return (o && o[0xA] == 1) ? o : NULL;
}

/* 0x4A1620 (ret 4): the eco value of a player: the sector's own count (this + 0x10018 + 4 * p) plus the
   building counts (0x4261D0 of 0x6E4F80, types 0x2A, 0x29, 0x28) times three factors of the player's
   race record (0x7D19B4 + 0x30 * p selects a 0x112F0-byte record) */
int CC_THISCALL S4R_EcoSectors_Value(char *self, int p)
{
    if (p < 1 || p > 8)
        return 0;
    unsigned rec = *(unsigned *)(0x007D19B4 + 0x30 * p) * 70384u;
    void *counts = (void *)0x006E4F80;
    int a = FUN_004261d0_BuildingCount(counts, p, 0x2A, 1) * *(int *)(0x00695CC0 + rec);
    int b = FUN_004261d0_BuildingCount(counts, p, 0x29, 1) * *(int *)(0x00695970 + rec);
    int c = FUN_004261d0_BuildingCount(counts, p, 0x28, 1) * *(int *)(0x00695620 + rec);
    return *(int *)(self + 0x10018 + 4 * p) + a + b + c;
}

/* The sector object keeps, per slot (this + 0xAA + 2 * n), the first id of a list of objects linked
   through +0x28 (previous) and +0x2A (next), with the slot at +0xC of each member. */

/* 0x49A7C0 (ret 4): the first id of slot n */
int CC_THISCALL S4R_Sector_FirstId(char *self, int n) { return *(uint16_t *)(self + 0xAA + 2 * n); }

/* 0x49A730 (ret 8): put object id at the front of slot n.
   bug of the original kept: an invalid object gives a null pointer which is written through */
void CC_THISCALL S4R_Sector_Push(char *self, int n, unsigned id)
{
    char *obj = ValidObject(id);
    *(uint16_t *)(obj + 0x28) = 0;
    unsigned head = *(uint16_t *)(self + 0xAA + 2 * n);
    if (head)
        *(uint16_t *)(g_objects[head] + 0x28) = (uint16_t)id;
    *(uint16_t *)(obj + 0x2A) = (uint16_t)head;
    *(uint16_t *)(self + 0xAA + 2 * n) = (uint16_t)id;
    *(unsigned *)(obj + 0x14) |= 0x40;
}

/* 0x49A7E0 (ret 4): unlink object id from its slot */
void CC_THISCALL S4R_Sector_Remove(char *self, unsigned id)
{
    char    *obj  = g_objects[id];
    uint16_t prev = *(uint16_t *)(obj + 0x28), next = *(uint16_t *)(obj + 0x2A);
    if (prev)
        *(uint16_t *)(g_objects[prev] + 0x2A) = next;
    else
        *(uint16_t *)(self + 0xAA + 2 * *(uint16_t *)(obj + 0xC)) = next;
    if (next)
        *(uint16_t *)(g_objects[next] + 0x28) = prev;
    *(uint16_t *)(obj + 0x2A) = 0;
    *(uint16_t *)(obj + 0x28) = 0;
    *(unsigned *)(obj + 0x14) &= ~0x40u;
}

/* The iterator of a player's sectors: a std::list<unsigned short> (head node at +0x84, count +0x88,
   current node +0x8C; node: next, prev, value at +8) */
struct ListNode { ListNode *next, *prev; uint16_t value; };

/* 0x4B8B70 */
void CC_THISCALL S4R_SectorIter_Reset(char *self)
{
    ListNode *head = *(ListNode **)(self + 0x84);
    *(ListNode **)(self + 0x8C) = head->next;
}

/* 0x4B8B80: the next id, 0 at the end (which also rewinds) */
int CC_THISCALL S4R_SectorIter_Next(char *self)
{
    ListNode *head = *(ListNode **)(self + 0x84);
    ListNode *cur  = *(ListNode **)(self + 0x8C);
    if (*(int *)(self + 0x88) != 0 && cur != head) {
        *(ListNode **)(self + 0x8C) = cur->next;
        return cur->value;
    }
    *(ListNode **)(self + 0x8C) = head->next;
    return 0;
}

/* 0x472930: cell index of an object (position at +0x18: x low word, y high word) */
unsigned CC_THISCALL S4R_Object_CellIndex(char *self)
{
    int pos = *(int *)(self + 0x18);
    return (unsigned)((pos >> 16) * g_mapSize + (pos & 0xFFFF));
}

struct UShortVec { void *alloc; uint16_t *first, *last, *end; };

static unsigned UShortVec_Size(const UShortVec *v) { return v->first ? (unsigned)(v->last - v->first) : 0; }

static void UShortVec_PushBack(UShortVec *v, uint16_t value)
{
    if (v->end - v->last >= 1) {
        *v->last++ = value;
        return;
    }
    int size   = (int)UShortVec_Size(v);
    int growth = (v->first && size > 1) ? size : 1;
    int total  = size + growth;
    uint16_t *mem = (uint16_t *)operator new((size_t)(total < 0 ? 0 : total) * 2);
    for (int i = 0; i < size; i++)
        mem[i] = v->first[i];
    mem[size] = value;
    operator delete(v->first);
    v->end   = mem + total;
    v->first = mem;
    v->last  = mem + size + 1;
}

/* the event as the original builds it: no target handle (extra 0) */
static void EcoSector_SendEvent(char *obj, unsigned lParam)
{
    CEvn_Event ev(0x1B, 0, lParam);
    ev.extra   = 0;
    ev.handled = 0;
    ((void (CC_THISCALL *)(void *, CEvn_Event *))VFUNC(obj, 20))(obj, &ev);
}

static void EcoSectors_Step(char *self)
{
    for (int p = 1; p <= g_numPlayers; p++) {
        UShortVec *vec    = (UShortVec *)(self + 0x1004C + 0x10 * (p - 1));
        char      *iter   = (char *)(0x007D1BF0 + 0x90 * (p - 1));
        int        target = *(int *)(0x0072CEE8 + 0x10C * (p - 1));
        int        value  = S4R_EcoSectors_Value(self, p);
        int        diff   = target - (int)UShortVec_Size(vec) - value;

        if (diff < 0) {
            int n = -diff;
            int size = (int)UShortVec_Size(vec);
            int k = size < n ? size : n;
            if (k > 0) {
                int i = 0;
                do {
                    if (n == 0)
                        break;
                    unsigned id  = vec->last[-1];
                    char    *obj = g_objects[id];
                    if (obj && obj[0xA] == 1) {
                        EcoSector_SendEvent(obj, 0);
                        unsigned slot  = S4R_Object_CellIndex(obj);
                        unsigned rec   = *(unsigned *)(0x009040FC + 20 * g_slotIndexTable[slot]);
                        char *sector   = (char *)g_ecoSectorObjects[rec >> 16];
                        if (sector)
                            S4R_Sector_Push(sector, 1, id);
                        vec->last--; /* the original also runs trivial copy / destroy helpers on ushorts */
                        n--;
                    }
                } while (++i < k);
            }
        } else {
            while (diff > 0) {
                bool taken = false;
                S4R_SectorIter_Reset(iter);
                int it = S4R_SectorIter_Next(iter);
                if (!it)
                    break;
                for (;;) {
                    if (diff == 0)
                        break;
                    char *sector = (char *)g_ecoSectorObjects[it];
                    if (sector && (unsigned char)sector[0x12] == (unsigned)p) {
                        int id = S4R_Sector_FirstId(sector, 1);
                        if (id) {
                            char *o = g_objects[id];
                            /* bug of the original kept: an object that is not valid (type != 1) gives a
                               null pointer which is used right away */
                            char *obj = (o && o[0xA] == 1) ? o : NULL;
                            EcoSector_SendEvent(obj, 1);
                            uint16_t oid = *(uint16_t *)(obj + 8);
                            S4R_Sector_Remove(sector, oid);
                            UShortVec_PushBack(vec, oid);
                            taken = true;
                            diff--;
                        }
                    }
                    it = S4R_SectorIter_Next(iter);
                    if (!it)
                        break;
                }
                if (!taken)
                    break;
            }
        }
    }
}

void CC_THISCALL S4R_EcoSectors_Step(char *self) { EcoSectors_Step(self); }

void CC_THISCALL S4R_EcoSectors_Update(char *self)
{
    int &counter = *(int *)(self + 0x10014);
    if (++counter >= 0x20) {
        EcoSectors_Step(self);
        counter = 0;
    }
}

/* ------------------------------------------------------------------------ */
/* 0x4F0BC0: the player colours as seen by the local player                  */
/* ------------------------------------------------------------------------ */

/* three dwords per player from 0x7D1410 (player 1): own (0x7D1470), allied (0x7D147C) or enemy
   (0x7D1488) colours; players are allied when their team (0x8076DC + 4 * player) is the same */
#define g_playerColors(p) ((int *)(0x007D1410 + 0xC * ((p) - 1)))
#define g_ownColors       ((int *)0x007D1470)
#define g_allyColors      ((int *)0x007D147C)
#define g_enemyColors     ((int *)0x007D1488)
#define g_playerTeam(p)   GAME_VAR(int, 0x008076DC + 4 * (p))

void CC_CDECL S4R_UpdatePlayerColors()
{
    int team = g_playerTeam(g_localPlayer);
    int n    = g_numPlayers;
    if (n < 1)
        return;
    int enemy2 = g_enemyColors[2]; /* read once, before the loop */
    for (int p = 1; p <= n; p++) {
        int *c = g_playerColors(p);
        if (p == g_localPlayer) {
            c[0] = g_ownColors[0], c[1] = g_ownColors[1], c[2] = g_ownColors[2];
        } else if (g_playerTeam(p) == team) {
            c[0] = g_allyColors[0], c[1] = g_allyColors[1], c[2] = g_allyColors[2];
        } else {
            c[0] = g_enemyColors[0], c[1] = g_enemyColors[1], c[2] = enemy2;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* 0x4BA120: CStatistic, per tick                                            */
/* ------------------------------------------------------------------------ */

/* a record of 0x1128 bytes per player p at this + 4 + 0x1128 * p (player 0 unused) */
#define g_pGameSettingsObj  GAME_VAR(char *, 0x007B65C0)
#define g_statSnapshotDone  GAME_VAR(uint8_t, 0x0079F3C4)

/* 0x4BA0B0: land share in percent (the tiling's area of the player * 100 / all land), and its maximum */
void CC_THISCALL S4R_Statistic_UpdateLand(char *self)
{
    int n = g_numPlayers;
    for (int p = 1; p <= n; p++) {
        int *share = (int *)((char *)self + 0x1CC8 + 0x1128 * (p - 1));
        int *best  = (int *)((char *)self + 0x2198 + 0x1128 * (p - 1));
        *share     = ((int (CC_THISCALL *)(void *, int))VFUNC(g_pTiling, 15))(g_pTiling, p);
        int total  = ((int (CC_THISCALL *)(void *))VFUNC(g_pTiling, 13))(g_pTiling);
        int v      = *share * 100 / total;
        *share     = v;
        *best      = *best > v ? *best : v;
    }
}

/* 0x4b72f0: the first coded value of player p (no range check, as the original): the word at 0x7D1B6C + 0x90 * p,
   XOR 0x27356334 */
int CC_CDECL S4R_StatValueA(int player)
{
    return (int)(*(const uint32_t *)((uintptr_t)0x007D1B6C + 0x90u * (unsigned)player) ^ 0x27356334u);
}

/* 0x4b74d0: the second coded value of player p, 0 when p is not in 1..count: the word at 0x7D1B70 + 0x90 * p,
   XOR 0x17A65B3C */
int CC_CDECL S4R_StatValueB(int player)
{
    if ((unsigned)(player - 1) >= (unsigned)g_numPlayers)
        return 0;
    return (int)(*(const uint32_t *)((uintptr_t)0x007D1B70 + 0x90u * (unsigned)player) ^ 0x17A65B3Cu);
}

/* 0x4BA070: two values per player from S4R_StatValueA / S4R_StatValueB */
void CC_THISCALL S4R_Statistic_UpdateValues(char *self)
{
    int n = g_numPlayers;
    for (int p = 1; p <= n; p++) {
        int *v = (int *)((char *)self + 0x218C + 0x1128 * (p - 1));
        v[0]   = S4R_StatValueA(p);
        v[1]   = S4R_StatValueB(p);
    }
}

/* the record fields of the statistic of a player: STAT_I(record, offset) */
#define STAT_I(rec, off)  (*(int *)((rec) + (off)))
#define FUN_00507950_AiPlayerValue ((int (CC_CDECL *)(int))0x00507950)  /* the first value of an AI player (0 if none) */
#define FUN_004261d0_BuildingsPair ((int (CC_THISCALL *)(void *, int, int, int))0x004261D0) /* a = player, b = index, c = 0 first dword, 1 second, 2 sum */
#define BUILDINGS_OBJ     ((void *)0x006E4F80)
#define g_statDivisor     GAME_VAR(int, 0x0079F3B0) /* the divisor of the statistic (1000 when not positive) */

/* 0x4b9ce0: the statistic of player p (1-based) in the record at `rec` (this = the record of p, at base + 4 + 0x1128 * p).
   The value is +0x1124 when that is positive, 0x100 when +0xBA0 is 0x100, otherwise a weighted sum of the record's values
   (over g_statDivisor), the player's +0xBA0, and 30 times the least of 12 building counts, clamped in steps. The value is
   then scaled in the game type 3, and the record keeps the maxima of +0x1070 and +0x1074. */
void CC_THISCALL S4R_PlayerStat_Update(char *rec, int player)
{
    int v;
    if (STAT_I(rec, 0x1124) >= 1) {
        v = STAT_I(rec, 0x1124);
    } else if (STAT_I(rec, 0xBA0) == 0x100) {
        v = 0x100;
    } else {
        int  s1   = STAT_I(rec, 0xBA8) + STAT_I(rec, 0xBAC) * 2 + STAT_I(rec, 0xBA4);
        int  kind = *(int *)(0x007D19D8 + 0x30 * player);
        bool isAi = g_gameSettings && (kind == 2 || kind == 3) &&
                    ((char (CC_THISCALL *)(void *))VFUNC(g_pAI, 4))(g_pAI) && FUN_00507950_AiPlayerValue(player) >= 2;
        int c = isAi ? s1 : (STAT_I(rec, 0xBB4) + STAT_I(rec, 0xBB8) * 2 + STAT_I(rec, 0xBB0)) * 2;

        int div  = g_statDivisor > 0 ? g_statDivisor : 1000;
        int least = FUN_004261d0_BuildingsPair(BUILDINGS_OBJ, player, 0x40, 1);
        for (int k = 0x41; k <= 0x4B; k++) {
            int b = FUN_004261d0_BuildingsPair(BUILDINGS_OBJ, player, k, 1);
            if (b < least)
                least = b;
        }
        v = ((s1 + c) * 0x100 + 0x7F) / div + STAT_I(rec, 0xBA0) + least * 0x1E;

        if (v > 0x80) {
            int t = (v - 0x80) / 2;
            v     = t + 0x80;
            if (v > 0x100) {
                int t2 = (t - 0x80) / 2;
                v      = t2 + 0x100;
                if (v > 0x140) {
                    v = (t2 - 0x40) / 2 + 0x140;
                    if (v > 0x180)
                        v = 0x180;
                }
            }
        }
    }

    char *gt = GAME_VAR(char *, 0x00A326C0);
    if (gt && *(int *)(gt + 0x50) == 3)
        v = (v < 4) ? 1 : (v + ((v >> 31) & 3)) >> 2;

    STAT_I(rec, 0xBC0) = v;
    STAT_I(rec, 0xBBC) = (v < 0x101) ? 0x100 : (v - 0x100) / 2 + 0x100;
    if (STAT_I(rec, 0x1070) <= STAT_I(rec, 0xBBC))
        STAT_I(rec, 0x1070) = STAT_I(rec, 0xBBC);
    if (STAT_I(rec, 0x1074) <= v)
        STAT_I(rec, 0x1074) = v;
}

/* 0x4BA040: the per-player statistics */
void CC_THISCALL S4R_Statistic_UpdatePlayers(char *self)
{
    int n = g_numPlayers;
    for (int p = 1; p <= n; p++)
        S4R_PlayerStat_Update((char *)self + 0x112C + 0x1128 * (p - 1), p);
}

/* 0x4BA120: CStatistic::Update; once in a game, when the settings' +0x2C0 is positive, the 0xAC bytes
   at +0xA08 of each of the 9 records are copied to +0x107C */
void CC_THISCALL S4R_Statistic_Update(char *self)
{
    S4R_Statistic_UpdateLand(self);
    S4R_Statistic_UpdateValues(self);
    S4R_Statistic_UpdatePlayers(self);
    if (*(int *)(g_pGameSettingsObj + 0x2C0) > 0 && !g_statSnapshotDone) {
        g_statSnapshotDone = 1;
        for (int i = 0; i < 9; i++)
            memcpy((char *)self + 0x107C + 0x1128 * i, (char *)self + 0xA08 + 0x1128 * i, 0x2B * 4);
    }
}

/* test switch (not part of the original): S4REBUILD_TRACESEED=N logs the random state and checksums
   of two map layers every N ticks, to compare runs of the rebuilt and the original code */
static void TraceSeed()
{
    static int every = -1;
    if (every < 0) {
        char v[16] = "";
        every = GetEnvironmentVariableA("S4REBUILD_TRACESEED", v, sizeof v) ? atoi(v) : 0;
    }
    unsigned tick = GT_INT(0);
    if (every <= 0 || tick % (unsigned)every != 0)
        return;
    unsigned size = GAME_VAR(unsigned, 0x006829A8), cells = size * size;
    const uint8_t  *level = GAME_VAR(const uint8_t *, 0x00681E0C);
    const uint16_t *word  = GAME_VAR(const uint16_t *, 0x006829A4);
    unsigned        sumLevel = 0, sumWord = 0;
    for (unsigned i = 0; i < cells; i++) {
        sumLevel = sumLevel * 31 + level[i];
        sumWord  = sumWord * 31 + word[i];
    }
    /* the statistics object (0x9A70 bytes) and the player colours */
    unsigned       sumStat = 0;
    const uint8_t *stat    = (const uint8_t *)g_statistic;
    for (unsigned i = 0; i < 0x9A70; i++)
        sumStat = sumStat * 31 + stat[i];
    for (unsigned i = 0; i < 8 * 3; i++)
        sumStat = sumStat * 31 + ((const unsigned *)0x007D1410)[i];
    S4R_Log("tick %u: seed %08X counter %u levels %08X words %08X stat %08X", tick, GT_INT(0x2C), GT_INT(0x30), sumLevel,
            sumWord, sumStat);
}

bool CC_CDECL S4R_GameRun_Run()
{
    {
        unsigned counter = GT_INT(0x30), tick = GT_INT(0), seed = GT_INT(0x2C);
        if (TraceEntry *e = TraceNext()) {
            e->format = (const char *)0x00654C14; /* "==> GameRun::Run(): tick %u, seed 0x%08x, counter %u" */
            e->a      = tick;
            e->b      = seed;
            e->c      = counter;
        }
    }
    /* the rebuilt steps below are called through their original addresses, so S4REBUILD_SKIP can
       switch between the rebuilt and the original code */
    ((void (CC_CDECL *)(void))0x004E4BD0)(); /* S4R_UpdateCamera */
    ((bool (CC_CDECL *)(void))0x004CAF90)(); /* S4R_CheckPlayTimeReminder */
    Trace((const char *)0x00654BE4); /* "--> Logic::Update()" */
    ((void (CC_THISCALL *)(CLogic *))0x004B2860)(g_pLogic);
    Trace((const char *)0x00654BB8); /* "--> AI::Update()" */
    ((void (CC_THISCALL *)(void *))VFUNC(g_pAI, 6))(g_pAI);
    Trace((const char *)0x00654B88); /* "--> Tiling::Update()" */
    ((void (CC_THISCALL *)(void *))VFUNC(g_pTiling, 2))(g_pTiling);
    Trace((const char *)0x00654B58); /* "--> Script::Update()" */
    FUN_0047dd10_Script_Update(g_pScript, GT_INT(0));
    Trace((const char *)0x00654B28); /* "--> Animal::Update()" */
    FUN_00415e80_Animal_Update(g_animals);
    Trace((const char *)0x00654AF8); /* "--> Sound::Update()" */
    g_pMusic->Update(); /* sound.cpp */
    Trace((const char *)0x00654AC4); /* "--> EcoSector::Update()" */
    ((void (CC_THISCALL *)(void *))0x0049FEE0)(g_ecoSectors); /* S4R_EcoSectors_Update */
    Trace((const char *)0x00654A94); /* "--> Minimap::Update()" */
    ((void (CC_CDECL *)(void))0x004F0BC0)(); /* S4R_UpdatePlayerColors */
    Trace((const char *)0x00654A60); /* "--> Statistic::Update()" */
    ((void (CC_THISCALL *)(void *))0x004BA120)(g_statistic); /* S4R_Statistic_Update */
    Trace((const char *)0x00654A2C); /* "--> End of CGameRun::Run()" */
    TraceSeed();
    return true;
}
