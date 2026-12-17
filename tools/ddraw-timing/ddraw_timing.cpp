/*
 * ddraw_timing.cpp - a timing shim in front of the game's DirectDraw wrapper (Exe\ddraw.dll, kept as Exe\ddraw_wrap.dll).
 *
 * Installed as Exe\ddraw.dll. It forwards all 22 exports to ddraw_wrap.dll (the original wrapper, which loads the system
 * ddraw.dll) and hooks DirectDrawCreate / DirectDrawCreateEx. The vtables of the returned IDirectDraw objects and of the
 * surfaces they create are patched in place, so Blt, BltFast, Flip, GetDC, ReleaseDC, Lock and Unlock are timed with
 * QueryPerformanceCounter, per surface role (primary, back buffer, offscreen / texture, system / video memory, size).
 * Every 30 frames (a Flip, or a Blt to a primary surface) a table is written to ddraw_timing.log next to this DLL:
 * calls and milliseconds per frame, per method and role. Surface creations are logged with their flags.
 * S4T_PASSTHRU=1 in the environment leaves the vtables alone (measures the overhead of the shim itself).
 * The numbers are inclusive: wrapper time plus system ddraw time.
 */
#define INITGUID
#include <windows.h>
#include <ddraw.h>
#include <stdio.h>
#include <string.h>

enum { M_BLT, M_BLTFAST, M_FLIP, M_GETDC, M_RELEASEDC, M_LOCK, M_UNLOCK, M_COUNT };
static const char *kMethodName[M_COUNT] = {"Blt", "BltFast", "Flip", "GetDC", "ReleaseDC", "Lock", "Unlock"};

/* surface vtable slots (the same up to slot 35 in IDirectDrawSurface .. IDirectDrawSurface7) */
enum { S_QI = 0, S_BLT = 5, S_BLTFAST = 7, S_FLIP = 11, S_GETATTACHED = 12, S_GETDC = 17, S_LOCK = 25, S_RELEASEDC = 26, S_UNLOCK = 32, S_SETCOLORKEY = 29, S_SLOTS = 36 };
/* IDirectDraw vtable slots */
enum { D_QI = 0, D_CREATESURFACE = 6 };

#define MAXTAG 64
static char gTagName[MAXTAG][72];
static int gTagCount = 0;
static int gTagPrimary[MAXTAG];
static volatile LONG gCalls[M_COUNT][MAXTAG];
static volatile long long gTicks[M_COUNT][MAXTAG];
static volatile LONG gFails[M_COUNT][MAXTAG];

static CRITICAL_SECTION gLock;
static HANDLE gLog = INVALID_HANDLE_VALUE;
static HMODULE gWrap = NULL;
static LARGE_INTEGER gFreq;
static bool gPassthru = false;

static void Log(const char *fmt, ...)
{
    if (gLog == INVALID_HANDLE_VALUE) return;
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    int n = _vsnprintf(buf, sizeof(buf) - 2, fmt, ap);
    va_end(ap);
    if (n < 0) n = (int)sizeof(buf) - 2;
    buf[n++] = '\n';
    DWORD w;
    WriteFile(gLog, buf, (DWORD)n, &w, NULL);
}

/* ---- surface -> tag map ---- */
static const int kMapSize = 4096;
static void *gMapKey[kMapSize];
static int gMapTag[kMapSize];
static void MapSet(void *p, int tag)
{
    unsigned h = ((unsigned)(size_t)p >> 4) & (kMapSize - 1);
    for (int i = 0; i < kMapSize; i++, h = (h + 1) & (kMapSize - 1))
        if (gMapKey[h] == p || gMapKey[h] == NULL) { gMapKey[h] = p; gMapTag[h] = tag; return; }
}
static int MapGet(void *p)
{
    unsigned h = ((unsigned)(size_t)p >> 4) & (kMapSize - 1);
    for (int i = 0; i < kMapSize; i++, h = (h + 1) & (kMapSize - 1)) {
        if (gMapKey[h] == p) return gMapTag[h];
        if (gMapKey[h] == NULL) break;
    }
    return 0; /* tag 0: unknown */
}
static int TagFor(const char *name, bool primary)
{
    EnterCriticalSection(&gLock);
    int t = -1;
    for (int i = 0; i < gTagCount; i++)
        if (strcmp(gTagName[i], name) == 0) { t = i; break; }
    if (t < 0) {
        if (gTagCount < MAXTAG) { t = gTagCount++; strncpy(gTagName[t], name, sizeof(gTagName[t]) - 1); gTagPrimary[t] = primary; }
        else t = MAXTAG - 1;
    }
    LeaveCriticalSection(&gLock);
    return t;
}

/* ---- vtable table ---- */
struct VtInfo { void **vt; bool surface; void *orig[S_SLOTS]; };
static VtInfo gVt[16];
static int gVtCount = 0;
static VtInfo *FindVt(void *obj)
{
    void **vt = *(void ***)obj;
    for (int i = 0; i < gVtCount; i++)
        if (gVt[i].vt == vt) return &gVt[i];
    return NULL;
}

/* ---- Blt broken down by destination, source, flags: calls, ticks, source pixels ---- */
struct BltPair { int dst, src; DWORD flags; LONG calls; long long ticks; long long pixels; };
static BltPair gPairs[128];
static int gPairCount = 0;
static void AccountPair(int dst, int src, DWORD flags, long long ticks, long long pixels)
{
    EnterCriticalSection(&gLock);
    BltPair *p = NULL;
    for (int i = 0; i < gPairCount; i++)
        if (gPairs[i].dst == dst && gPairs[i].src == src && gPairs[i].flags == flags) { p = &gPairs[i]; break; }
    if (!p && gPairCount < 128) { p = &gPairs[gPairCount++]; p->dst = dst; p->src = src; p->flags = flags; }
    if (p) { p->calls++; p->ticks += ticks; p->pixels += pixels; }
    LeaveCriticalSection(&gLock);
}

/* ---- accounting and the dump ---- */
static long long gFrames = 0, gWindowStart = 0;
static void Dump()
{
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    double wall = (double)(now.QuadPart - gWindowStart) * 1000.0 / (double)gFreq.QuadPart;
    Log("== window of 30 frames, wall %.1f ms per frame (frames so far %lld)", wall / 30.0, gFrames);
    double total = 0;
    for (int t = 0; t < gTagCount; t++)
        for (int m = 0; m < M_COUNT; m++) {
            LONG c = gCalls[m][t];
            if (!c) continue;
            double ms = (double)gTicks[m][t] * 1000.0 / (double)gFreq.QuadPart;
            total += ms;
            LONG f = gFails[m][t];
            Log("  %-9s %-44s %7.2f calls/frame %8.3f ms/frame%s", kMethodName[m], gTagName[t], c / 30.0, ms / 30.0,
                f ? "  FAILED calls in window" : "");
            if (f) Log("    -> %ld failing calls in this window (method %s, surface '%s')", (long)f, kMethodName[m], gTagName[t]);
            gCalls[m][t] = 0; gTicks[m][t] = 0; gFails[m][t] = 0;
        }
    Log("  total in ddraw calls: %.3f ms per frame", total / 30.0);
    for (int i = 0; i < gPairCount; i++) {
        BltPair *p = &gPairs[i];
        if (!p->calls) continue;
        double ms = (double)p->ticks * 1000.0 / (double)gFreq.QuadPart;
        if (ms / 30.0 < 0.05) { p->calls = 0; p->ticks = 0; p->pixels = 0; continue; }
        Log("  Blt dst '%s' <- src '%s' flags=0x%lX: %.2f calls/frame, %.3f ms/frame, %.3f ms per call, avg src rect %lld px", gTagName[p->dst], gTagName[p->src], p->flags,
            p->calls / 30.0, ms / 30.0, ms / p->calls, p->pixels / p->calls);
        p->calls = 0; p->ticks = 0; p->pixels = 0;
    }
    gWindowStart = now.QuadPart;
}
static void Account(int m, void *surf, long long ticks)
{
    int t = MapGet(surf);
    InterlockedIncrement(&gCalls[m][t]);
    __sync_fetch_and_add(&gTicks[m][t], ticks);
    if (m == M_FLIP || (m == M_BLT && gTagPrimary[t])) {
        if (++gFrames % 30 == 0) Dump();
    }
}

#define TIMED_BEGIN LARGE_INTEGER a_, b_; QueryPerformanceCounter(&a_)
#define TIMED_END(m, s, hr) QueryPerformanceCounter(&b_); Account(m, s, b_.QuadPart - a_.QuadPart); if (FAILED(hr)) InterlockedIncrement(&gFails[m][MapGet(s)])

typedef HRESULT (WINAPI *PfnQI)(void *, REFIID, void **);
static void PatchVtable(void *obj, bool surface);

static HRESULT WINAPI H_Blt(void *s, RECT *d, void *src, RECT *sr, DWORD f, void *fx)
{
    VtInfo *v = FindVt(s);
    TIMED_BEGIN;
    HRESULT hr = ((HRESULT (WINAPI *)(void *, RECT *, void *, RECT *, DWORD, void *))v->orig[S_BLT])(s, d, src, sr, f, fx);
    TIMED_END(M_BLT, s, hr);
    long long px = sr ? (long long)(sr->right - sr->left) * (sr->bottom - sr->top) : 0;
    AccountPair(MapGet(s), src ? MapGet(src) : 0, f, b_.QuadPart - a_.QuadPart, px);
    return hr;
}
static HRESULT WINAPI H_BltFast(void *s, DWORD x, DWORD y, void *src, RECT *sr, DWORD f)
{
    VtInfo *v = FindVt(s);
    TIMED_BEGIN;
    HRESULT hr = ((HRESULT (WINAPI *)(void *, DWORD, DWORD, void *, RECT *, DWORD))v->orig[S_BLTFAST])(s, x, y, src, sr, f);
    TIMED_END(M_BLTFAST, s, hr);
    return hr;
}
static HRESULT WINAPI H_Flip(void *s, void *target, DWORD f)
{
    VtInfo *v = FindVt(s);
    TIMED_BEGIN;
    HRESULT hr = ((HRESULT (WINAPI *)(void *, void *, DWORD))v->orig[S_FLIP])(s, target, f);
    TIMED_END(M_FLIP, s, hr);
    return hr;
}
static HRESULT WINAPI H_GetDC(void *s, HDC *dc)
{
    VtInfo *v = FindVt(s);
    TIMED_BEGIN;
    HRESULT hr = ((HRESULT (WINAPI *)(void *, HDC *))v->orig[S_GETDC])(s, dc);
    TIMED_END(M_GETDC, s, hr);
    return hr;
}
static HRESULT WINAPI H_ReleaseDC(void *s, HDC dc)
{
    VtInfo *v = FindVt(s);
    TIMED_BEGIN;
    HRESULT hr = ((HRESULT (WINAPI *)(void *, HDC))v->orig[S_RELEASEDC])(s, dc);
    TIMED_END(M_RELEASEDC, s, hr);
    return hr;
}
static HRESULT WINAPI H_Lock(void *s, RECT *r, void *desc, DWORD f, HANDLE ev)
{
    VtInfo *v = FindVt(s);
    TIMED_BEGIN;
    HRESULT hr = ((HRESULT (WINAPI *)(void *, RECT *, void *, DWORD, HANDLE))v->orig[S_LOCK])(s, r, desc, f, ev);
    TIMED_END(M_LOCK, s, hr);
    return hr;
}
static HRESULT WINAPI H_Unlock(void *s, void *r)
{
    VtInfo *v = FindVt(s);
    TIMED_BEGIN;
    HRESULT hr = ((HRESULT (WINAPI *)(void *, void *))v->orig[S_UNLOCK])(s, r);
    TIMED_END(M_UNLOCK, s, hr);
    return hr;
}

static int gKeyLogs = 0;
static HRESULT WINAPI H_SetColorKey(void *s, DWORD f, void *key)
{
    VtInfo *v = FindVt(s);
    HRESULT hr = ((HRESULT (WINAPI *)(void *, DWORD, void *))v->orig[S_SETCOLORKEY])(s, f, key);
    if (gKeyLogs < 300) {
        gKeyLogs++;
        Log("SetColorKey on '%s' (%p) flags=0x%lX hr=0x%lX", gTagName[MapGet(s)], s, f, (unsigned long)hr);
    }
    return hr;
}

static bool IsDdIid(REFIID r)
{
    return IsEqualGUID(r, IID_IDirectDraw) || IsEqualGUID(r, IID_IDirectDraw2) || IsEqualGUID(r, IID_IDirectDraw4) || IsEqualGUID(r, IID_IDirectDraw7);
}
static bool IsSurfIid(REFIID r)
{
    return IsEqualGUID(r, IID_IDirectDrawSurface) || IsEqualGUID(r, IID_IDirectDrawSurface2) || IsEqualGUID(r, IID_IDirectDrawSurface3) ||
           IsEqualGUID(r, IID_IDirectDrawSurface4) || IsEqualGUID(r, IID_IDirectDrawSurface7);
}

static void TagFromDesc(void *surf, const DDSURFACEDESC2 *d, const char *how)
{
    DWORD caps = d->ddsCaps.dwCaps;
    char name[72];
    const char *role = (caps & DDSCAPS_PRIMARYSURFACE) ? "primary" : (caps & DDSCAPS_BACKBUFFER) ? "back" : (caps & DDSCAPS_TEXTURE) ? "texture" : "offscreen";
    const char *mem = (caps & DDSCAPS_VIDEOMEMORY) ? "vid" : (caps & DDSCAPS_SYSTEMMEMORY) ? "sys" : "anymem";
    bool prim = (caps & DDSCAPS_PRIMARYSURFACE) != 0;
    if (prim) _snprintf(name, sizeof(name), "primary");
    else _snprintf(name, sizeof(name), "%s %s %lux%lu%s%s", role, mem, (d->dwFlags & DDSD_WIDTH) ? d->dwWidth : 0, (d->dwFlags & DDSD_HEIGHT) ? d->dwHeight : 0,
                   (caps & DDSCAPS_3DDEVICE) ? " 3d" : "", (caps & DDSCAPS_FLIP) ? " flip" : "");
    int t = TagFor(name, prim);
    MapSet(surf, t);
    Log("%s %p: tag '%s'  ddsdFlags=0x%lX caps=0x%lX backbuffers=%lu  pf: flags=0x%lX bits=%lu R=%lX G=%lX B=%lX A=%lX", how, surf, name,
        d->dwFlags, caps, (d->dwFlags & DDSD_BACKBUFFERCOUNT) ? d->dwBackBufferCount : 0,
        (d->dwFlags & DDSD_PIXELFORMAT) ? d->ddpfPixelFormat.dwFlags : 0, (d->dwFlags & DDSD_PIXELFORMAT) ? d->ddpfPixelFormat.dwRGBBitCount : 0,
        (d->dwFlags & DDSD_PIXELFORMAT) ? d->ddpfPixelFormat.dwRBitMask : 0, (d->dwFlags & DDSD_PIXELFORMAT) ? d->ddpfPixelFormat.dwGBitMask : 0,
        (d->dwFlags & DDSD_PIXELFORMAT) ? d->ddpfPixelFormat.dwBBitMask : 0, (d->dwFlags & DDSD_PIXELFORMAT) ? d->ddpfPixelFormat.dwRGBAlphaBitMask : 0);
}

static HRESULT WINAPI H_SurfQI(void *s, REFIID iid, void **out)
{
    VtInfo *v = FindVt(s);
    HRESULT hr = ((PfnQI)v->orig[S_QI])(s, iid, out);
    if (SUCCEEDED(hr) && out && *out && IsSurfIid(iid)) {
        PatchVtable(*out, true);
        if (*out != s) MapSet(*out, MapGet(s));
    }
    return hr;
}
static HRESULT WINAPI H_GetAttached(void *s, void *caps, void **out)
{
    VtInfo *v = FindVt(s);
    HRESULT hr = ((HRESULT (WINAPI *)(void *, void *, void **))v->orig[S_GETATTACHED])(s, caps, out);
    if (SUCCEEDED(hr) && out && *out) {
        PatchVtable(*out, true);
        DDSURFACEDESC2 d; memset(&d, 0, sizeof(d));
        d.dwFlags = DDSD_CAPS; d.ddsCaps.dwCaps = DDSCAPS_BACKBUFFER | ((DDSCAPS *)caps)->dwCaps;
        TagFromDesc(*out, &d, "attached surface");
    }
    return hr;
}
static HRESULT WINAPI H_CreateSurface(void *dd, DDSURFACEDESC2 *desc, void **out, void *outer)
{
    VtInfo *v = FindVt(dd);
    HRESULT hr = ((HRESULT (WINAPI *)(void *, void *, void **, void *))v->orig[D_CREATESURFACE])(dd, desc, out, outer);
    if (SUCCEEDED(hr) && out && *out) {
        PatchVtable(*out, true);
        TagFromDesc(*out, desc, "CreateSurface");
    } else if (FAILED(hr)) {
        Log("CreateSurface failed hr=0x%lX ddsdFlags=0x%lX caps=0x%lX", (unsigned long)hr, desc ? desc->dwFlags : 0, desc ? desc->ddsCaps.dwCaps : 0);
    }
    return hr;
}
static HRESULT WINAPI H_DdQI(void *dd, REFIID iid, void **out)
{
    VtInfo *v = FindVt(dd);
    HRESULT hr = ((PfnQI)v->orig[D_QI])(dd, iid, out);
    if (SUCCEEDED(hr) && out && *out && IsDdIid(iid)) PatchVtable(*out, false);
    return hr;
}

static void PatchVtable(void *obj, bool surface)
{
    if (gPassthru || !obj) return;
    void **vt = *(void ***)obj;
    EnterCriticalSection(&gLock);
    for (int i = 0; i < gVtCount; i++)
        if (gVt[i].vt == vt) { LeaveCriticalSection(&gLock); return; }
    if (gVtCount >= 16) { LeaveCriticalSection(&gLock); return; }
    VtInfo *v = &gVt[gVtCount];
    v->vt = vt; v->surface = surface;
    memcpy(v->orig, vt, (surface ? S_SLOTS : 8) * sizeof(void *));
    DWORD old;
    VirtualProtect(vt, S_SLOTS * sizeof(void *), PAGE_EXECUTE_READWRITE, &old);
    if (surface) {
        vt[S_QI] = (void *)H_SurfQI; vt[S_BLT] = (void *)H_Blt; vt[S_BLTFAST] = (void *)H_BltFast; vt[S_FLIP] = (void *)H_Flip;
        vt[S_GETATTACHED] = (void *)H_GetAttached; vt[S_GETDC] = (void *)H_GetDC; vt[S_RELEASEDC] = (void *)H_ReleaseDC;
        vt[S_LOCK] = (void *)H_Lock; vt[S_UNLOCK] = (void *)H_Unlock; vt[S_SETCOLORKEY] = (void *)H_SetColorKey;
    } else {
        vt[D_QI] = (void *)H_DdQI; vt[D_CREATESURFACE] = (void *)H_CreateSurface;
    }
    VirtualProtect(vt, S_SLOTS * sizeof(void *), old, &old);
    gVtCount++;
    LeaveCriticalSection(&gLock);
    Log("patched %s vtable %p (object %p)", surface ? "surface" : "IDirectDraw", vt, obj);
}

typedef HRESULT (WINAPI *PfnCreate)(GUID *, void **, IUnknown *);
typedef HRESULT (WINAPI *PfnCreateEx)(GUID *, void **, REFIID, IUnknown *);
extern "C" HRESULT WINAPI S4T_DirectDrawCreate(GUID *g, void **out, IUnknown *outer)
{
    PfnCreate fn = (PfnCreate)GetProcAddress(gWrap, "DirectDrawCreate");
    HRESULT hr = fn ? fn(g, out, outer) : E_FAIL;
    if (SUCCEEDED(hr) && out && *out) PatchVtable(*out, false);
    return hr;
}
extern "C" HRESULT WINAPI S4T_DirectDrawCreateEx(GUID *g, void **out, REFIID iid, IUnknown *outer)
{
    PfnCreateEx fn = (PfnCreateEx)GetProcAddress(gWrap, "DirectDrawCreateEx");
    HRESULT hr = fn ? fn(g, out, iid, outer) : E_FAIL;
    if (SUCCEEDED(hr) && out && *out && IsDdIid(iid)) PatchVtable(*out, false);
    return hr;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        InitializeCriticalSection(&gLock);
        QueryPerformanceFrequency(&gFreq);
        LARGE_INTEGER n; QueryPerformanceCounter(&n); gWindowStart = n.QuadPart;
        char dir[MAX_PATH];
        GetModuleFileNameA(inst, dir, MAX_PATH);
        char *slash = strrchr(dir, '\\');
        if (slash) *(slash + 1) = 0;
        char path[MAX_PATH];
        _snprintf(path, sizeof(path), "%sddraw_wrap.dll", dir);
        gWrap = LoadLibraryA(path);
        _snprintf(path, sizeof(path), "%sddraw_timing.log", dir);
        gLog = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        char env[8];
        gPassthru = GetEnvironmentVariableA("S4T_PASSTHRU", env, sizeof(env)) && env[0] == '1';
        TagFor("unknown", false);
        Log("ddraw_timing shim loaded (wrapper %p, passthrough %d)", gWrap, gPassthru);
    }
    return TRUE;
}
