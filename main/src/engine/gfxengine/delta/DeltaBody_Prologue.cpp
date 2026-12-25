/*
 * DeltaBody_Prologue.cpp - the first block of the landscape delta draw, DeltaBody::Prologue: the original range
 * [0x18C25610, 0x18C258C0) of GfxEngine.dll (the entry of RenderLandscapeDelta). The registers are the state_ locals,
 * loaded at entry and stored back on every exit. S[N / 4] is [esp+N] after the four prologue pushes; inside a push
 * sequence the offset is N minus 4 per pending push, as the listing shows it.
 *
 * Accepted entries: 0x18C25610 (the draw), 0x18C25811 (the loop head, a block start of this range) and 0x18C25838 (the
 * loop continue, jumped to from 0x18C27641).
 * Returned addresses: 0x18C258C0 (the cell block), 0x18C27637 (the row step, the emit blocks) and 0x18C27649 (the end of
 * the rows, the close of the frame). 0 with state_.result set when the draw returns.
 */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/delta/DeltaBody.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/DeltaRows.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine::delta {

using namespace engine::gfxengine::landscape;

namespace {

/* thiscall, no stack arguments, HRESULT in eax: the landscape surface's slot 1 (+0x08, IsLost) */
typedef uint32_t(CC_THISCALL *ThisRetFn)(void *self);

/* thiscall, three stack arguments, callee cleans: the landscape surface wrapper's slot 7 (+0x1C, the Lock of the software
 * path: two out-pointers and the flag 1) */
typedef uint32_t(CC_THISCALL *LockFn)(void *self, void *a1, void *a2, uint32_t a3);

/* stdcall, this pushed, callee cleans: the Direct3D scene object's slot 5 (+0x14, BeginScene) */
typedef uint32_t(CC_STDCALL *StdThisFn)(void *self);

/* cdecl, four stack arguments: the landscape grid setter 0x18C2E89A (Grid::Set) */
typedef void(CC_CDECL *GridSetFn)(uint32_t mode, int32_t columnsPlusOne, int32_t rowsPlusOne, uint32_t flags);

inline void *AddrPtr(int32_t v) { return (void *)(uintptr_t)(uint32_t)v; }
/* mov reg,[base+off] and mov [base+off],reg, for a 32-bit pointer base */
inline int32_t LoadWord(int32_t base, int32_t off) { return *(int32_t *)AddrPtr(Add32(base, off)); }
inline void StoreWord(int32_t base, int32_t off, int32_t v) { *(int32_t *)AddrPtr(Add32(base, off)) = v; }

} // namespace

/* 0x18C25610..0x18C258C0. Entries: see the header comment. */
uint32_t DeltaBody::Prologue(uint32_t addr)
{
    int32_t eax = state_.eax, ebx = state_.ebx, ecx = state_.ecx, edx = state_.edx;
    int32_t ebp = state_.ebp, edi = state_.edi, esi = state_.esi;
    uint32_t *S = state_.S;

    /* the registers go back to the state before every exit; Finish is a ret of the draw (state_.result is its al) */
    auto Store = [&]() {
        state_.eax = eax; state_.ebx = ebx; state_.ecx = ecx; state_.edx = edx;
        state_.ebp = ebp; state_.edi = edi; state_.esi = esi;
    };
    auto Exit = [&](uint32_t next) -> uint32_t { Store(); return next; };
    auto Finish = [&](bool result) -> uint32_t { state_.result = result; Store(); return 0; };

    switch (addr) {
    case 0x18C25811u: goto L18C25811;
    case 0x18C25838u: goto L18C25838;
    default: break;   /* 0x18C25610: the entry */
    }

    /* 0x18C25610..0x18C2562B: the map size of the landscape (0x18C39080) is compared with 2000; the draw flag is set */
    eax = DeltaRows::Min();
    DrawOk() = 1;                                          /* 0x18C25620: mov byte [0x18c3a504],1 */
    if (eax != 0x7d0) goto L18C2563A;                      /* 0x18C2562B: jne */
    return Finish(true);                                   /* 0x18C25630: mov al,1; ret */

L18C2563A:
    /* 0x18C2563A..0x18C2563F: the layer's map size is copied to MapStride */
    eax = LayerMapSize();
    MapStride() = eax;
    /* 0x18C25644..0x18C2564B: the cell array pointer, kept in [esp+0xC0] */
    eax = (int32_t)LayerCells();
    S[0xC0 / 4] = (uint32_t)eax;
    if (eax != 0) goto L18C25661;                          /* 0x18C25652: jne */
    return Finish(true);                                   /* 0x18C25654: mov al,1; ret */

L18C25661:
    /* 0x18C25661..0x18C25674: the mode byte (bit 2 picks 1/512, else 1/256 as float, or 0 when the software path clears
     * it below) */
    eax = SetLow8(eax, LandscapeHwByte());     /* mov al,[0x18c38fcc] */
    landscape::ColumnOffsetBits() = 0x3B000000u;          /* 0x18C25666 */
    if (((uint8_t)eax & 4) != 0) goto L18C2567E;           /* 0x18C25672: test al,4; jg */
    landscape::ColumnOffsetBits() = 0x3B800000u;          /* 0x18C25674 */

L18C2567E:
    /* 0x18C2567E..0x18C25680: bit 0 picks the Direct3D path */
    if (((uint8_t)eax & 1) != 0) goto L18C256B1;           /* test al,1; jg */

    /* 0x18C25682..0x18C256A0: the software path: the device object (0x18C664F4), its initFlag at +0x6F4 */
    esi = GfxDevice::CurrentWord();
    landscape::ColumnOffsetBits() = 0;                    /* 0x18C25688 */
    if (esi == 0) goto L18C257DD;                          /* 0x18C25694: je */
    eax = SetLow8(eax, TileByte(esi, 0x6f4));              /* mov al,[esi+0x6f4] */
    if ((uint8_t)eax != 0) goto L18C256E5;                 /* test al,al; jne */
    return Finish(false);                                  /* 0x18C256A6..0x18C256B0: xor al,al; ret */

L18C256B1:
    /* 0x18C256B1..0x18C256D9: the Direct3D path: the device's surface (+0x38) and its flag at +0x6F5 */
    eax = GfxDevice::CurrentWord();
    if (eax == 0) goto L18C257DD;                          /* 0x18C256B8: je */
    ecx = SetLow8(ecx, TileByte(eax, 0x6f5));              /* mov cl,[eax+0x6f5] */
    if ((uint8_t)ecx == 0) goto L18C257DD;                 /* test cl,cl; je */
    ecx = LoadWord(eax, 0x38);                             /* mov ecx,[eax+0x38] */
    edx = LoadWord(ecx, 0);                                /* mov edx,[ecx] */
    eax = (int32_t)((ThisRetFn)((void **)AddrPtr(edx))[8 / 4])(AddrPtr(ecx));   /* call [edx+8] */
    if ((uint32_t)eax == 0x887601C2u) goto L18C257DD;      /* cmp eax,0x887601c2; je */
    esi = GfxDevice::CurrentWord();                   /* 0x18C256DF */

L18C256E5:
    /* 0x18C256E5..0x18C256F3: the first dword of the device is the vertex end; the view values */
    eax = LoadWord(esi, 0);                                /* mov eax,[esi] */
    ebp = MapViewGeometry::LeftGuiBorderWidth();
    edi = MapViewGeometry::ViewWidth();
    VertexEnd() = (uint32_t)eax;                           /* mov [0x18ca11d8],eax */

    /* 0x18C256F8..0x18C2572C: the view scale, (((0x18C38FD8 - ebp) << 14) + edi) << 2) / edi; the y offset */
    eax = MapViewGeometry::RenderWidth();
    ecx = MapViewGeometry::ViewHeight();
    eax = Sub32(eax, ebp);                                 /* sub eax,ebp */
    ebx = ecx;                                             /* mov ebx,ecx */
    eax = Shl32(eax, 14);                                  /* shl eax,0xe */
    eax = Add32(eax, edi);                                 /* add eax,edi */
    S[0xA4 / 4] = (uint32_t)edi;                           /* mov [esp+0xa4],edi */
    eax = Shl32(eax, 2);                                   /* shl eax,2 */
    eax = eax / edi;                                       /* cdq; idiv edi */
    S[0x6C / 4] = (uint32_t)ebx;                           /* mov [esp+0x6c],ebx */
    S[0xD8 / 4] = (uint32_t)eax;                           /* mov [esp+0xd8],eax */

    /* 0x18C25724..0x18C2573C: the column count (0x18C38FDC << 16 + ecx) / ecx, and the row base ebp */
    eax = MapViewGeometry::RenderHeight();
    eax = Shl32(eax, 16);                                  /* shl eax,0x10 */
    eax = Add32(eax, ecx);                                 /* add eax,ecx */
    eax = eax / ecx;                                       /* cdq; idiv ecx */
    ecx = (int32_t)S[0xE4 / 4];                            /* mov ecx,[esp+0xe4]: the second argument */
    ebp = Add32(Add32(eax, ecx), 2);                       /* lea ebp,[eax+ecx+2] */
    eax = MapStride();                                     /* mov eax,[0x18ca07f8] */
    S[0xB8 / 4] = (uint32_t)ebp;                           /* mov [esp+0xb8],ebp */
    edx = Add32(ebp, 3);                                   /* lea edx,[ebp+3] */
    if (edx >= eax) goto L18C25774;                        /* cmp edx,eax; jge */
    if (ebp <= 0) goto L18C25774;                          /* test ebp,ebp; jle */

    /* 0x18C25753..0x18C2576D: the row end is pulled back by a fifth of a table byte (imul by 0x66666667) */
    ecx = (int32_t)TileByte(ebp, (GFX_ADDR(S4R_rowMaxHeights) + 0x3));              /* mov cl,[ebp+0x18c76793] (ecx zero-extended) */
    edx = (int32_t)(((int64_t)0x66666667 * (int64_t)ecx) >> 32);   /* imul ecx: the high dword in edx */
    edx = edx >> 1;                                        /* sar edx,1 */
    eax = (int32_t)((uint32_t)edx >> 31);                  /* mov eax,edx; shr eax,0x1f */
    edx = Add32(edx, eax);                                 /* add edx,eax */
    ebp = Add32(ebp, edx);                                 /* add ebp,edx */
    S[0xB8 / 4] = (uint32_t)ebp;                           /* mov [esp+0xb8],ebp */

L18C25774:
    /* 0x18C25774..0x18C2578B: the column origin (-((0x18C39020 << 16) + ebx)) and the first column extent */
    eax = MapViewGeometry::ScrollFracY();
    eax = Shl32(eax, 16);                                  /* shl eax,0x10 */
    eax = Add32(eax, ebx);                                 /* add eax,ebx */
    eax = Sub32(0, eax);                                   /* neg eax */
    S[0x3C / 4] = (uint32_t)eax;                           /* mov [esp+0x3c],eax */
    eax = edi;                                             /* mov eax,edi */
    edx = edi >> 31;                                       /* cdq */
    eax = Sub32(eax, edx);                                 /* sub eax,edx */
    eax = eax >> 1;                                        /* sar eax,1 */
    eax = Sub32(0, eax);                                   /* neg eax */
    S[0xBC / 4] = (uint32_t)eax;                           /* mov [esp+0xbc],eax */

    /* 0x18C25794..0x18C2579B: the half of the viewport width, without the negation */
    eax = edi;                                             /* mov eax,edi */
    edx = edi >> 31;                                       /* cdq */
    eax = Sub32(eax, edx);                                 /* sub eax,edx */
    eax = eax >> 1;                                        /* sar eax,1 */
    S[0xB4 / 4] = (uint32_t)eax;                           /* mov [esp+0xb4],eax */

    /* 0x18C257A2..0x18C257A9: bit 0 of the mode byte picks the Direct3D path at 0x18C25852 */
    eax = SetLow8(eax, LandscapeHwByte());     /* mov al,[0x18c38fcc] */
    if (((uint8_t)eax & 1) != 0) goto L18C25852;           /* test al,1; jg */

    /* 0x18C257AF..0x18C257CB: the software path: Lock on the landscape surface (+0x38, slot 7 at +0x1C), this = esi,
     * arguments [esp+0xC8] (pushed last, the first argument), [esp+0xC4] and 1 */
    esi = LoadWord(esi, 0x38);                             /* mov esi,[esi+0x38] */
    {
        void *arg1 = &S[0xC8 / 4];                         /* lea ecx,[esp+0xcc] after the push of 1 */
        void *arg2 = &S[0xC4 / 4];                         /* lea eax,[esp+0xc4] before the pushes */
        eax = (int32_t)((LockFn)((void **)AddrPtr(LoadWord(esi, 0)))[0x1C / 4])(AddrPtr(esi), arg1, arg2, 1u);
    }
    if (eax == 0) goto L18C257EA;                          /* test eax,eax; je */
    ReportError((uint32_t)eax, "LockLandscapeSurfaceForSoftwareRendering");   /* LockLandscapeSurfaceForSoftwareRendering */

L18C257DD:
    /* 0x18C257DD..0x18C257E9: the draw returns false */
    return Finish(false);

L18C257EA:
    /* 0x18C257EA..0x18C2580E: the grid setter (cdecl, four arguments): [esp+0xC4] (mode), 0x18C38FD8 + 1, 0x18C38FDC + 1
     * and [esp+0xC8] (the last argument, pushed first) */
    eax = MapViewGeometry::RenderHeight();
    edx = (int32_t)S[0xC8 / 4];                            /* mov edx,[esp+0xc8] */
    ecx = MapViewGeometry::RenderWidth();
    eax = Add32(eax, 1);                                   /* inc eax */
    ecx = Add32(ecx, 1);                                   /* inc ecx (after the first push) */
    ((GridSetFn)0x18C2E89A)((uint32_t)S[0xC4 / 4], ecx, eax, (uint32_t)S[0xC8 / 4]);
    edx = (int32_t)S[0xC4 / 4];                            /* mov edx,[esp+0xc4] (the last push's read) */

L18C25811:
    /* 0x18C25811..0x18C2582B: the loop head; the row is ebx, [esp+0x80] keeps it */
    ebx = (int32_t)S[0xE4 / 4];                            /* mov ebx,[esp+0xe4] */
    S[0x80 / 4] = (uint32_t)ebx;                           /* mov [esp+0x80],ebx */
    if (ebx >= ebp) return Exit(0x18C27649u);              /* cmp ebx,ebp; jge */
    ecx = MapViewGeometry::ScrollFracX();
    eax = MapViewGeometry::LeftGuiBorderWidth();
    esi = VertexEndSigned();

L18C25838:
    /* 0x18C25838..0x18C25843: the row end is the map size (0x18C39080) minus two */
    edx = DeltaRows::Min();
    edx = Add32(edx, -2);
    if (ebx >= edx) return Exit(0x18C258C0u);              /* cmp ebx,edx; jge: the cell block */

    /* 0x18C25845..0x18C2584D: the row step (the origin of the row) and the jump to the emit blocks */
    edx = (int32_t)S[0x6C / 4];                            /* mov edx,[esp+0x6c] */
    S[0x3C / 4] = (uint32_t)Add32((int32_t)S[0x3C / 4], edx);   /* add dword [esp+0x3c],edx */
    return Exit(0x18C27637u);                              /* jmp 0x18C27637 */

L18C25852:
    /* 0x18C25852..0x18C25866: the Direct3D path: the lock counter of the landscape scene (device +0x708) */
    eax = Add32(esi, 0x708);                               /* lea eax,[esi+0x708] */
    ebx = -1;                                              /* or ebx,0xffffffff */
    S[0x98 / 4] = (uint32_t)eax;                           /* mov [esp+0x98],eax */
    eax = LoadWord(eax, 0);                                /* mov eax,[eax] */
    if (eax != 0) goto L18C258A4;                          /* test eax,eax; jne */

    /* 0x18C25868..0x18C25873: BeginScene of the scene object (+0x14), stdcall with this pushed */
    esi = LoadWord(esi, 0x14);                             /* mov esi,[esi+0x14] */
    eax = LoadWord(esi, 0);                                /* mov eax,[esi] */
    ebx = (int32_t)((StdThisFn)((void **)AddrPtr(eax))[0x14 / 4])(AddrPtr(esi));   /* push esi; call [eax+0x14] */
    if (ebx == 0) goto L18C25885;                          /* test ebx,ebx; je */
    ReportError((uint32_t)ebx, "BeginLandscapeScene");   /* BeginLandscapeScene */

L18C25885:
    /* 0x18C25885..0x18C25893: the lock counter is incremented; a failed BeginScene (ebx != 0) is an error */
    eax = (int32_t)S[0x98 / 4];                            /* mov eax,[esp+0x98] */
    ecx = LoadWord(eax, 0);                                /* mov ecx,[eax] */
    ecx = Add32(ecx, 1);                                   /* inc ecx */
    StoreWord(eax, 0, ecx);                                /* mov [eax],ecx */
    if (ebx == 0) goto L18C25811;                          /* je 0x18C25811 */
    ReportError((uint32_t)ebx, "BeginLandscapeScene");   /* 0x18C2589F: jmp 0x18C257D5 */
    return Finish(false);                                  /* 0x18C257DD */

L18C258A4:
    /* 0x18C258A4..0x18C258BB: the lock counter was not 0: the warning of BB_Support (level 0, the counter as argument),
     * then the error with ebx (-1) */
    engine::gfxengine::GfxImports::trace(0u, "GFX ENGINE: WARNING: LandscapeScene Lockcounter is %d instead of 0", (uint32_t)eax);
    ReportError((uint32_t)ebx, "BeginLandscapeScene");   /* BeginLandscapeScene */
    return Finish(false);                                  /* 0x18C257DD */
}

} // namespace engine::gfxengine::delta
