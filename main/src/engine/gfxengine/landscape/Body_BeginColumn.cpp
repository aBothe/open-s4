/*
 * Body_BeginColumn.cpp - Body::BeginColumn, [0x18C23568, 0x18C23ADB) of GfxEngine.dll: the entry of the body (0x18C23568,
 * the non-Direct3D path after the surface call, or 0x18C23620, the Direct3D path with BeginScene), the start of a
 * column and its first corner tile. The other blocks of the body are in the other Body_*.cpp files.
 *
 * Stack model: S[N / 4] is [esp+N] of the landscape draw function after its prologue (P). The prologue pushes four
 * registers and does `sub esp,0xF0`, so P is the stack pointer of the body, and the caller's arguments are at
 * [P+0x104] (arg1) and [P+0x108] (arg2). The surface call of the non-Direct3D path writes [P+0xF0] and [P+0xFC] as
 * out-pointers (0x18C23529..0x18C23546); the grid setter takes them as mode and flags.
 *
 * No recursion: BeginColumn runs one block and returns the address of the next block (0x18C23ADB or a re-entry in this
 * file). Everything the next block needs goes back into the BodyState, which Body keeps.
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block; the gotos are the
 * original jumps. All variables are declared at the top, so no goto jumps over an initialisation.
 */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/landscape/Body.hpp"
#include "engine/gfxengine/landscape/CornerSample.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/Grid.hpp"
#include "engine/gfxengine/FoggingState.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/RowMaxHeights.hpp"

namespace engine::gfxengine::landscape {

/* stdcall, this only: IDirect3DDevice7::BeginScene through the device's object (device +0x14, slot 5) */
typedef uint32_t(CC_STDCALL *BeginSceneFn)(void *self);

/* leaves the body at addr: the registers and flags go back into the state; the dispatcher runs the block at addr */
static BodyBlock SaveNext(BodyState &st, BodyBlock addr, int32_t eax, int32_t ebx, int32_t ecx, int32_t edx,
                         int32_t ebp, int32_t edi, int32_t esi, uint8_t cl, uint8_t al, uint8_t dl)
{
    st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp; st.edi = edi; st.esi = esi;
    st.cl = cl; st.al = al; st.dl = dl;
    return addr;
}

/* the draw returns result: the dispatcher stops at 0 */
static BodyBlock Finish(BodyState &st, bool result)
{
    st.result = result;
    return BodyBlock::Done;
}

#define HANDOFF(addr) SaveNext(st, (addr), eax, ebx, ecx, edx, ebp, edi, esi, cl, al, dl)

/* one run of the body from entry (0x18C23568, 0x18C23620, 0x18C23590, 0x18C235D7), returns the next block's address
 * (0 when the draw has returned, with st.result). The stack and the registers are in st. */
BodyBlock Body::BeginColumn(BodyBlock entry)
{
    BodyState &st = state_;
    uint32_t *S = st.S;
    uint8_t *B = reinterpret_cast<uint8_t *>(S); /* byte view of the stack: [esp+0x13], [esp+0x2F], [esp+0x1B] */
    const uint32_t arg2 = S[0x108 / 4];
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint8_t cl = st.cl, al = st.al, dl = st.dl;

    if (entry == BodyBlock::Start || entry == BodyBlock::StartDirect3D)
        edi = (int32_t)S[0x38 / 4];   /* 0x18C234EA: the y offset of the frame seeds the loop of a new draw */
    if (entry == BodyBlock::DirtyRectTest)
        goto dirtyRectTest;
    if (entry == BodyBlock::ColumnSetup)
        goto columnSetup;
    if (entry == BodyBlock::StartDirect3D)
        goto startDirect3D;
    if (entry == BodyBlock::ColumnFlag)
        goto columnFlag;

    /* 0x18C23568..0x18C2358D: the grid setter gets (mode, clip width + 1, clip height + 1, flags) */
    Grid::Set(S[0xF0 / 4], (int32_t)RenderConfig().width + 1,
                            (int32_t)RenderConfig().height + 1, S[0xFC / 4]);
    goto columnSetup;

startDirect3D:
    {
        /* 0x18C23620..0x18C2366A: the Direct3D entry. BeginScene is called on the object at device +0x14 (stdcall, this
         * only); the counter at device +0x708 must be zero, otherwise it is traced and the draw fails (0x18C23670).
         * A failed BeginScene is reported once here and again at 0x18C23665 (the second report), and the draw fails. */
        uint8_t *device = reinterpret_cast<uint8_t *>(GfxDevice::Current());
        uint32_t *counter = (uint32_t *)(device + 0x708);
        if (*counter != 0) {
            engine::gfxengine::GfxImports::trace(0, "GFX ENGINE: WARNING: LandscapeScene Lockcounter is %d instead of 0", *counter);
            ReportError(0xFFFFFFFFu, "BeginLandscapeScene");
            return Finish(st, false);
        }
        void *scene = *(void **)(device + 0x14);
        uint32_t hr = ((BeginSceneFn)VTableOf(scene)[0x14 / 4])(scene);   /* device slot 5 (+0x14) */
        if (hr != 0)
            ReportError(hr, "BeginLandscapeScene");          /* 0x18C2364E */
        *counter = *counter + 1;                                            /* 0x18C23656 */
        if (hr == 0)
            goto columnSetup;
        ReportError(hr, "BeginLandscapeScene");              /* 0x18C23665 .. 0x18C23558 */
        return Finish(st, false);
    }

columnSetup:
    /* 0x18C23590..0x18C235D1: the view origin, the row bias and the argument compared with the column limit */
    ebp = MapViewGeometry::LeftGuiBorderWidth();
    edx = MapViewGeometry::ScrollFracX();
    eax = (int32_t)S[0xD0 / 4];
    esi = VertexEndSigned();
    ebx = (int32_t)MapViewGeometry::ViewWidth() >> 16;   /* 0x18C235A9 sar ebx,16 */
    ebp = ebp - ebx;
    ebx = (int32_t)arg2;                                   /* 0x18C235AE */
    ebp = ebp - edx;
    edx = -1;
    ebp = (int32_t)((uint32_t)ebp << 16);
    S[0xD8 / 4] = (uint32_t)ebp;
    S[0x78 / 4] = (uint32_t)edx;
    S[0xB8 / 4] = (uint32_t)ebx;
    if (ebx >= eax)
        return HANDOFF(BodyBlock::Finish); /* 0x18C235D1 jge: the column is past the last one */

dirtyRectTest:
    /* 0x18C235D7..0x18C235E3: the first dirty-rectangle test; edi is the loop's running y offset (it is not reloaded here) */
    eax = (int32_t)S[0x54 / 4];
    B[0x13] = 1;                                           /* 0x18C235DB */
    if (eax == -1)
        return HANDOFF(BodyBlock::ColumnFlag);                 /* 0x18C235E3 je */

    /* 0x18C235E9..0x18C23610: the second test, only when the flag at [esp+0x2F] is set */
    if (B[0x2F] == 0)
        goto loadDirtyFlag;
    eax = (int32_t)S[0x58 / 4];
    if (eax != 0)
        goto checkBottomRow;
    ecx = (int32_t)S[0x50 / 4] + edi;
    ecx = ecx >> 16;
    if (ecx >= (int32_t)S[0x60 / 4])
        goto checkBottomRow;
    edi = edi + (int32_t)S[0xA0 / 4];
    S[0x38 / 4] = (uint32_t)edi;
    return HANDOFF(BodyBlock::NextRow);                     /* 0x18C2361B jmp: the row epilogue (EmitSecondTriangle) */

checkBottomRow:
    /* 0x18C2368C..0x18C236EF: the rows of the clip, the column limit and the first table lookup of ebx */
    ecx = (int32_t)S[0x60 / 4];
    if (ecx != (int32_t)RenderConfig().height)
        goto testDirtyFlag;
    edx = (int32_t)S[0x50 / 4];
    ecx = edx + edx;
    edx = edi - ecx;
    edx = edx >> 16;
    if (edx <= eax)
        goto testDirtyFlag;
    edx = (int32_t)S[0x78 / 4];
    if (edx != -1)
        goto checkLastRow;
    if (ebx < 0)
        return HANDOFF(BodyBlock::Finish);                 /* 0x18C236B5 jl */
    if (ebx >= (int32_t)LayerMapSize())
        return HANDOFF(BodyBlock::Finish);                 /* 0x18C236C1 jge */
    {
        /* 0x18C236C7..0x18C236E1: edx = ebx + ((table byte * 0x66666667) >> 32) / 2, rounded to zero */
        int64_t p = (int64_t)0x66666667 * (int64_t)RowMaxHeights::Table()[ebx];
        int32_t hi = (int32_t)(p >> 32);
        hi >>= 1;
        hi += (int32_t)((uint32_t)hi >> 31);
        edx = hi + ebx;
        S[0x78 / 4] = (uint32_t)edx;
    }
    goto loadDirtyFlag;

checkLastRow:
    if (ebx > edx)
        return HANDOFF(BodyBlock::Finish);                 /* 0x18C236E9 jg */

loadDirtyFlag:
    eax = (int32_t)S[0x58 / 4];

testDirtyFlag:
    if (eax != 0)
        goto checkBottomRowFlag;
    ecx = (int32_t)S[0x50 / 4] + edi;
    ecx = ecx >> 16;
    if (ecx < (int32_t)S[0x60 / 4])
        goto clearColumnFlag;

checkBottomRowFlag:
    ecx = (int32_t)RenderConfig().height;
    if ((int32_t)S[0x60 / 4] != ecx)
        goto columnFlag;
    ecx = (int32_t)S[0x50 / 4];
    ecx = ecx + ecx;
    edi = edi - ecx;
    edi = edi >> 16;
    if (edi <= eax)
        goto columnFlag;
    edx = (int32_t)S[0x78 / 4];
    if (edx != -1)
        goto checkDirtyEnd;
    if (ebx < 0)
        goto rowOutsideMap;
    if (ebx >= (int32_t)LayerMapSize())
        goto rowOutsideMap;
    {
        int64_t p = (int64_t)0x66666667 * (int64_t)RowMaxHeights::Table()[ebx];
        int32_t hi = (int32_t)(p >> 32);
        hi >>= 1;
        hi += (int32_t)((uint32_t)hi >> 31);
        edx = hi + ebx;
        S[0x78 / 4] = (uint32_t)edx;
    }
    goto columnFlag;

rowOutsideMap:
    S[0x78 / 4] = 0;
    goto clearColumnFlag;

checkDirtyEnd:
    if (ebx <= edx)
        goto columnFlag;

clearColumnFlag:
    B[0x13] = 0;

columnFlag:
    /* 0x18C23765..0x18C23789: the column flag from bit 0 of ebx; cl is the row-flag that the rest of the body reads */
    if ((ebx & 1) == 0)
        goto evenRow;
    S[0x48 / 4] = (uint32_t)ebp;
    cl = 1;
    goto setOddColumn;

evenRow:
    ecx = (int32_t)S[0xDC / 4];
    ebp = ebp + ecx;
    cl = 0;
    S[0x48 / 4] = (uint32_t)ebp;

setOddColumn:
    /* 0x18C23781..0x18C2378D: the flag at 0x18CA11F1 is cl, inverted when ebx is negative */
    if (ebx >= 0) {
        OddColumn() = cl;
    } else {
        OddColumn() = cl;
        cl = (cl == 0) ? 1 : 0;
        OddColumn() = cl;
    }

    /* 0x18C23796..0x18C237B5: the value saved at [esp+0x9C] is zero below the row limit */
    eax = ColumnCount();
    edx = FoggingState::Unk18CA11F4();
    S[0x9C / 4] = (uint32_t)edx;
    if (ebx < eax)
        S[0x9C / 4] = 0;

    /* 0x18C237B7..0x18C237E8: the tile index of this column (uses scaleX at [esp+0xE4]) */
    edx = (int32_t)S[0x104 / 4];                           /* 0x18C237BC: arg1 */
    eax = ebx - (ebx < 0 ? -1 : 0);                        /* cdq; sub eax,edx: ebx / 2 toward zero */
    ebp = eax >> 1;
    eax = (int32_t)S[0xE4 / 4];
    eax = eax + ebp;
    eax = eax + edx + 1;
    S[0x88 / 4] = (uint32_t)eax;
    eax = Imul(ebx, MapStride());
    eax = eax + ebp;
    eax = eax + edx;
    edx = 0;
    edx = (uint8_t)cl;
    S[0xD4 / 4] = (uint32_t)eax;
    S[0x4C / 4] = (uint32_t)edx;
    edx = edx + eax;

    /* 0x18C237F9..0x18C23811: the tile pointer edi and the row base of the second arg */
    eax = (int32_t)S[0xF4 / 4];
    edi = eax + edx * 4;
    edx = (int32_t)S[0x104 / 4];
    eax = edx + ebp;
    S[0x34 / 4] = (uint32_t)eax;

    /* 0x18C23811..0x18C23850: when the byte at [esp+0x13] is clear, the column offset of the view is recomputed */
    if (B[0x13] == 0) {
        ecx = (int32_t)S[0x5C / 4];
        eax = RenderConfig().width;
        if (ecx == eax) {
            /* 0x18C23826..0x18C2384F: edx = [0x88] + ((((view y - ecx) + edx) << 16) / W) - 1 */
            eax = MapViewGeometry::LeftGuiBorderWidth();
            edx = (int32_t)S[0x54 / 4];
            eax = eax - ecx;
            ecx = (int32_t)S[0x88 / 4];
            eax = eax + edx;
            eax = (int32_t)((uint32_t)eax << 16);
            eax = eax / (int32_t)S[0xC0 / 4];              /* cdq; idiv [esp+0xC0] */
            edx = ecx + eax - 1;
            S[0x88 / 4] = (uint32_t)edx;
        } else {
            /* 0x18C23852..0x18C23887: the y step along the column, added to the tile pointer and the running sum */
            edx = (int32_t)S[0x54 / 4];
            eax = ecx;
            ecx = MapViewGeometry::LeftGuiBorderWidth();
            eax = eax - ecx;
            ecx = (int32_t)S[0xC0 / 4];
            eax = eax - edx;
            eax = (int32_t)((uint32_t)eax << 16);
            eax = eax / ecx;                               /* cdq; idiv ecx */
            edx = (int32_t)S[0x34 / 4];
            edx = edx + eax;
            edi = edi + eax * 4;                           /* lea edi,[edi+eax*4] */
            eax = Imul(eax, ecx);
            ecx = (int32_t)S[0x48 / 4];
            S[0x34 / 4] = (uint32_t)edx;
            ecx = ecx + eax;
            S[0x48 / 4] = (uint32_t)ecx;
        }
        cl = OddColumn();                /* 0x18C23889 */
    }

    /* 0x18C2388F..0x18C238B1: the column parity bit xor the row flag, and |ebx| & 7 (signed fix-up) */
    B[0xBC] = (uint8_t)((((uint32_t)S[0x34 / 4] & 1u) ^ (uint32_t)cl));
    {
        int32_t absB = ebx < 0 ? (int32_t)(0u - (uint32_t)ebx) : ebx;   /* 0x18C2389E..0x18C238A8 */
        int32_t m = Mod8Fixup(absB);                       /* 0x18C238A5..0x18C238B1 */
        S[0x14 / 4] = (uint32_t)m;
        /* 0x18C238B5..0x18C238C7: st0 = m * 0x3396C + 0x3A514 (float), stored to 0x18C76784 */
        float v = (float)m * ColumnStep() + ColumnOffset();
        ColumnTempA() = v;
        float f;
        if (cl != 0) {
            /* 0x18C238CF..0x18C238F5: the row-minus-ebp value, plus 0x18C33970 */
            eax = (int32_t)S[0x34 / 4] - ebp;
            int32_t m2 = Mod8Fixup(eax);
            S[0x14 / 4] = (uint32_t)m2;
            f = (float)m2 * ColumnStep() + ColumnBase();
        } else {
            /* 0x18C238F7..0x18C23912: the same without the constant add */
            ecx = (int32_t)S[0x34 / 4] - ebp;
            int32_t m2 = Mod8Fixup(ecx);
            S[0x14 / 4] = (uint32_t)m2;
            f = (float)m2 * ColumnStep();
        }
        /* 0x18C23918..0x18C2392B: if f < 0x18C33978 then f += 0x18C3397C; f += 0x18C3A514; store 0x18C76788 */
        if (f < ColumnThreshold())
            f = f + ColumnScale();
        f = f + ColumnOffset();
        ColumnTempB() = f;
    }

    /* 0x18C23931..0x18C2394E: dl = 0 <= ebx < stride (before the increment); ebx is incremented and saved */
    ecx = MapStride();
    dl = (ebx >= 0 && ebx < ecx) ? 1 : 0;
    ebx = ebx + 1;
    S[0xF8 / 4] = (uint32_t)ebx;

    /* 0x18C23955..0x18C23965: the flag [esp+0x1B] is set for 0 <= ebx < stride, cleared otherwise */
    B[0x1B] = (ebx >= 0 && ebx < ecx) ? 1 : 0;

    /* 0x18C23965..0x18C2397D: ebx is reloaded from [esp+0x34]; al = 0 <= [0x4C] + ebx < stride */
    ebx = (int32_t)S[0x34 / 4];
    eax = (int32_t)S[0x4C / 4] + ebx;
    al = (eax >= 0 && eax < ecx) ? 1 : 0;
    ebp = (int32_t)S[0x9C / 4];
    B[0x13] = al;
    CornerPhase() = ebp;                   /* 0x18C2398A, before the branch below */
    if (dl == 0 || al == 0)
        goto leftCornerOutside;                                    /* 0x18C23990 / 0x18C23996 */

    /* 0x18C2399E..0x18C23A70: the corner; its diffuse colour stays in ebx until the vertex writes */
    {
        const CornerSample c = CornerSample::At(edi, ebp);
        S[0x64 / 4] = (uint32_t)c.lift;
        S[0x74 / 4] = c.diffuse;
        S[0x84 / 4] = c.specular;
        S[0x30 / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xC4] = c.flagged;
        ebx = (int32_t)c.diffuse;
    }
    goto leftCornerDone;

leftCornerOutside:
    /* 0x18C23A72..0x18C23A99: the corner outside the map */
    {
        const CornerSample c = CornerSample::Outside();
        S[0x64 / 4] = (uint32_t)c.lift;
        S[0x74 / 4] = c.diffuse;
        S[0x84 / 4] = c.specular;
        S[0x30 / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xC4] = c.flagged;
        ebx = (int32_t)c.diffuse;
    }

leftCornerDone:
    /* 0x18C23AA1..0x18C23ABD: the last column sets the flag 0x18CA11F8 to 15 */
    edx = (int32_t)ColumnCount() - 1;
    eax = (int32_t)S[0xB8 / 4];
    if (eax == edx)
        CornerPhase() = 0xF;

    /* 0x18C23ABD..0x18C23ACF: the tile pointer advances by one row of the stride; the flag at [esp+0x13] picks the path */
    eax = MapStride() << 2;
    S[0x14 / 4] = (uint32_t)eax;
    edi = edi + eax;
    S[0x70 / 4] = (uint32_t)edi;
    if (B[0x13] == 0)
        return HANDOFF(BodyBlock::CornerOutsideMap);                 /* 0x18C23AD5 je */

    /* 0x18C23ADB: the path with the flag at [esp+0x1B] starts the SampleCorners blocks */
    return HANDOFF(BodyBlock::SampleCorners);
}

} // namespace engine::gfxengine::landscape
