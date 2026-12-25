/*
 * CameraBody_BeginColumn.cpp - CameraBody::BeginColumn, [0x18C2C6A6, 0x18C2CC40) of GfxEngine.dll: the entry of the body (0x18C2C6A6,
 * the non-Direct3D path after the surface call, or 0x18C2C77C, the Direct3D path with BeginScene), the start of a
 * column and its first corner tile. The other blocks of the body are in the other Body_*.cpp files.
 *
 * Stack model: S[N / 4] is [esp+N] of the camera window draw (0x18C2C240) after its prologue (P). The prologue does
 * `sub esp,0xF0` and pushes ebx, ebp, esi and edi, so P is the stack pointer of the body, the return address is at
 * P+0x100, and the caller's arguments are at [P+0x104] (arg1) and [P+0x108] (arg2). [P+0xE4] is a local, written before
 * this block at 0x18C2C336. The surface call of the non-Direct3D path writes [P+0xF0] and [P+0xFC] as out-pointers
 * (0x18C2C66D..0x18C2C680); the grid setter takes [P+0xFC] as its flags.
 *
 * No recursion: BeginColumn runs one block and returns the address of the next block (0x18C2CC40 or a re-entry in this
 * file). Everything the next block needs goes back into the CameraBodyState, which Body keeps.
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block; the gotos are the
 * original jumps. All variables are declared at the top, so no goto jumps over an initialisation.
 */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/camera/CameraBody.hpp"
#include "engine/gfxengine/camera/CameraGlobals.hpp"
#include "engine/gfxengine/landscape/CornerSample.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/Grid.hpp"
#include "engine/gfxengine/FoggingState.hpp"
#include "engine/gfxengine/CameraViewState.hpp"

namespace engine::gfxengine::camera {

using namespace engine::gfxengine::landscape;


/* stdcall, this only: IDirect3DDevice7::BeginScene through the device's object (device +0x14, slot 5) */
typedef uint32_t(CC_STDCALL *BeginSceneFn)(void *self);

/* leaves the body at addr: the registers and flags go back into the state; the dispatcher runs the block at addr */
static CameraBlock SaveNext(CameraBodyState &st, CameraBlock addr, int32_t eax, int32_t ebx, int32_t ecx, int32_t edx,
                         int32_t ebp, int32_t edi, int32_t esi, uint8_t cl, uint8_t al, uint8_t dl)
{
    st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp; st.edi = edi; st.esi = esi;
    st.cl = cl; st.al = al; st.dl = dl;
    return addr;
}

/* the draw returns result: the dispatcher stops at 0 */
static CameraBlock Finish(CameraBodyState &st, bool result)
{
    st.result = result;
    return CameraBlock::Done;
}

#define HANDOFF(addr) SaveNext(st, (addr), eax, ebx, ecx, edx, ebp, edi, esi, cl, al, dl)

/* one run of the body from entry (0x18C2C6A6, 0x18C2C77C, 0x18C2C6EF, 0x18C2C72B, 0x18C2C8D9), returns the next block's
 * address (0 when the draw has returned, with st.result). The stack and the registers are in st. */
CameraBlock CameraBody::BeginColumn(CameraBlock entry)
{
    CameraBodyState &st = state_;
    uint32_t *S = st.S;
    uint8_t *B = reinterpret_cast<uint8_t *>(S); /* byte view of the stack: [esp+0x13], [esp+0x2F], [esp+0x1B] */
    const uint32_t arg1 = S[0x104 / 4];
    const uint32_t arg2 = S[0x108 / 4];
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint8_t cl = st.cl, al = st.al, dl = st.dl;

    if (entry == CameraBlock::DirtyRectTest)
        goto dirtyRectTest;
    if (entry == CameraBlock::ColumnSetup)
        goto columnSetupJoin;
    if (entry == CameraBlock::StartDirect3D)
        goto startDirect3D;
    if (entry == CameraBlock::ColumnFlag)
        goto columnFlag;

    /* 0x18C2C6A6..0x18C2C6DF: the grid setter gets (mode, camera width + 1, camera height + 1, flags); mode is
     * [esp+0xF0] + 2 * (((flags * [0x18C39044]) >> 1) + [0x18C39040]) and flags is [esp+0xFC] */
    {
        uint32_t flags = S[0xFC / 4];
        uint32_t scaled = flags * CameraGridScale();   /* imul eax,[0x18C39044] */
        uint32_t mode = S[0xF0 / 4] + 2u * ((scaled >> 1) + CameraViewState::CameraWindowWord());
        Grid::Set(mode, CameraWidth() + 1, CameraHeight() + 1, flags);
    }
    goto columnSetup;

startDirect3D:
    {
        /* 0x18C2C77C..0x18C2C7B9: the Direct3D entry. esi is -1 until BeginScene returns its result. BeginScene is called
         * on the object at device +0x14 (stdcall, this only); the counter at device +0x708 must be zero, otherwise it is
         * traced and the draw fails (0x18C2C7CA). A failed BeginScene is reported once at 0x18C2C7A4 and again at
         * 0x18C2C7BF (CamBeginLandscapeScene), and the draw fails. */
        uint8_t *device = reinterpret_cast<uint8_t *>(GfxDevice::Current());
        uint32_t *counter = (uint32_t *)(device + 0x708);
        esi = -1;                                                           /* 0x18C2C77C or esi,0xffffffff */
        if (*counter != 0) {
            engine::gfxengine::GfxImports::trace(0, "GFX ENGINE: WARNING: LandscapeScene Lockcounter is %d instead of 0", *counter);
            ReportError(0xFFFFFFFFu, "CamBeginLandscapeScene");  /* 0x18C2C7DB */
            VerticesNeedOrigin() = 0;                                       /* 0x18C2C692 */
            return Finish(st, false);
        }
        void *scene = *(void **)(device + 0x14);
        uint32_t hr = ((BeginSceneFn)VTableOf(scene)[0x14 / 4])(scene);   /* device slot 5 (+0x14) */
        esi = (int32_t)hr;
        if (hr != 0)
            ReportError(hr, "BeginLandscapeScene");          /* 0x18C2C7A4: BeginLandscapeScene */
        *counter = *counter + 1;                                            /* 0x18C2C7B2 */
        if (hr == 0)
            goto columnSetup;
        ReportError(hr, "CamBeginLandscapeScene");              /* 0x18C2C7BF: CamBeginLandscapeScene */
        VerticesNeedOrigin() = 0;                                           /* 0x18C2C692 */
        return Finish(st, false);
    }

columnSetup:
    /* 0x18C2C6E2..0x18C2C6EE: esi is [0x18C39038], ebx is the second argument */
    esi = CameraViewState::CameraScroll().fracX;
    ebx = (int32_t)arg2;                                                    /* 0x18C2C6E8 */

columnSetupJoin:
    /* 0x18C2C6EF..0x18C2C721: the column limit, the view origin of the row (ebp comes in from the previous block) and the
     * argument compared with the column limit */
    eax = (int32_t)S[0xC8 / 4];
    S[0x8C / 4] = 0xFFFFFFFFu;                                              /* 0x18C2C6F6 */
    ebp = ebp >> 16;                                                        /* 0x18C2C701 sar ebp,0x10 */
    ebp = ebp + esi;                                                        /* 0x18C2C704 */
    esi = VertexEndSigned();                                                /* 0x18C2C706 */
    ebp = (int32_t)(0u - (uint32_t)ebp);                                    /* 0x18C2C70C neg */
    ebp = (int32_t)((uint32_t)ebp << 16);                                   /* 0x18C2C70E shl ebp,0x10 */
    S[0xD8 / 4] = (uint32_t)ebp;
    S[0xB8 / 4] = (uint32_t)ebx;
    if (ebx >= eax)
        return HANDOFF(CameraBlock::Finish); /* 0x18C2C721 jge: the column is past the last one */

    /* 0x18C2C727: the running y offset of the column starts at [esp+0x38] */
    edi = (int32_t)S[0x38 / 4];

dirtyRectTest:
    /* 0x18C2C72B..0x18C2C73B: the first dirty-rectangle test; edi is the loop's running y offset */
    eax = (int32_t)S[0x74 / 4];
    ecx = (int32_t)S[0x50 / 4];
    B[0x13] = 1;                                                            /* 0x18C2C733 */
    if (ecx == -1)
        return HANDOFF(CameraBlock::ColumnFlag);                                         /* 0x18C2C73B je */

    /* 0x18C2C741..0x18C2C772: the second test, only when the flag at [esp+0x2F] is set */
    cl = B[0x2F];
    if (cl == 0)
        goto testDirtyFlag;                                                     /* 0x18C2C747 je */
    ecx = (int32_t)S[0x54 / 4];
    if (ecx != 0)
        goto checkBottomRow;                                                     /* 0x18C2C753 jne */
    edx = (int32_t)S[0x5C / 4];
    ecx = Add32(eax, edi) >> 16;                                            /* 0x18C2C75D lea, sar */
    if (ecx >= edx)
        goto checkBottomRow;                                                     /* 0x18C2C765 jge */
    edi = edi + (int32_t)S[0x98 / 4];
    S[0x38 / 4] = (uint32_t)edi;
    return HANDOFF(CameraBlock::NextRow);                                             /* 0x18C2C772 jmp: the row epilogue */

checkBottomRow:
    /* 0x18C2C7E6..0x18C2C7F2: the rows of the clip, the column limit and the first table lookup of ebx */
    edx = (int32_t)S[0x5C / 4];
    ecx = CameraHeight();                                                   /* 0x18C2C7EA mov ecx,[0x18C3904C] */
    if (edx != ecx)
        goto testDirtyFlag;                                                     /* 0x18C2C7F2 jne */
    ecx = Add32(eax, eax);                                                  /* 0x18C2C7F4 lea ecx,[eax+eax] */
    edx = Sub32(edi, ecx) >> 16;                                            /* 0x18C2C7F7..0x18C2C7FF */
    ecx = (int32_t)S[0x54 / 4];
    if (edx <= ecx)
        goto testDirtyFlag;                                                     /* 0x18C2C804 jle */
    ecx = (int32_t)S[0x8C / 4];
    if (ecx != -1)
        goto checkLastRow;                                                     /* 0x18C2C810 jne */
    if (ebx < 0)
        return HANDOFF(CameraBlock::Finish);                                         /* 0x18C2C814 jl */
    if (ebx >= LayerMapSize())
        return HANDOFF(CameraBlock::Finish);                                         /* 0x18C2C820 jge */
    {
        /* 0x18C2C826..0x18C2C844: edx = ebx + ((table byte * 0x66666667) >> 32) / 2, rounded to zero */
        int64_t p = (int64_t)0x66666667 * (int64_t)CameraViewState::RowMaxHeight(ebx);
        int32_t hi = (int32_t)(p >> 32);
        hi >>= 1;
        hi += (int32_t)((uint32_t)hi >> 31);
        edx = hi + ebx;
        S[0x8C / 4] = (uint32_t)edx;
    }
    goto testDirtyFlag;                                                         /* 0x18C2C84B jmp */

checkLastRow:
    /* 0x18C2C84D..0x18C2C84F: the column is past the limit in [esp+0x8C] */
    if (ebx > ecx)
        return HANDOFF(CameraBlock::Finish);                                         /* 0x18C2C84F jg */

testDirtyFlag:
    /* 0x18C2C855..0x18C2C86B: the row test with [esp+0x54] and the column limit; falls to 0x18C2C86B when it does not
     * jump to 0x18C2C8D4 */
    ecx = (int32_t)S[0x54 / 4];
    if (ecx != 0)
        goto checkBottomRowFlag;                                                     /* 0x18C2C859 jne */
    edx = (int32_t)S[0x5C / 4];
    ecx = Add32(eax, edi) >> 16;                                            /* 0x18C2C861 lea, sar */
    if (ecx < edx)
        goto clearColumnFlag;                                                     /* 0x18C2C869 jl */

checkBottomRowFlag:
    /* 0x18C2C86B..0x18C2C87D: the row of the clip is the column limit: edi moves back by two rows */
    edx = (int32_t)S[0x5C / 4];
    ecx = CameraHeight();                                                   /* 0x18C2C86F mov ecx,[0x18C3904C] */
    if (edx != ecx)
        goto columnFlag;                                                     /* 0x18C2C877 jne */
    eax = Add32(eax, eax);                                                  /* 0x18C2C879 add eax,eax */
    edi = Sub32(edi, eax);                                                  /* 0x18C2C87B sub edi,eax */

    /* 0x18C2C87D..0x18C2C88F: the test of the row offset against [esp+0x54] (reached by fall-through) */
    eax = (int32_t)S[0x54 / 4];                                             /* 0x18C2C87D */
    edi = edi >> 16;                                                        /* 0x18C2C881 sar edi,16 */
    if (edi <= eax)
        goto columnFlag;                                                     /* 0x18C2C886 jle */
    eax = (int32_t)S[0x8C / 4];
    if (eax != -1)
        goto checkDirtyEnd;                                                     /* 0x18C2C892 jne */
    if (ebx < 0)
        goto rowOutsideMap;                                                     /* 0x18C2C896 jl */
    if (ebx >= LayerMapSize())
        goto rowOutsideMap;                                                     /* 0x18C2C89E jge */
    {
        /* 0x18C2C8A0..0x18C2C8BA: the same table step as at 0x18C2C826, stored to [esp+0x8C] */
        int64_t p = (int64_t)0x66666667 * (int64_t)CameraViewState::RowMaxHeight(ebx);
        int32_t hi = (int32_t)(p >> 32);
        hi >>= 1;
        hi += (int32_t)((uint32_t)hi >> 31);
        edx = hi + ebx;
        S[0x8C / 4] = (uint32_t)edx;
    }
    goto columnFlag;                                                         /* 0x18C2C8C1 jmp */

rowOutsideMap:
    /* 0x18C2C8C3..0x18C2C8CE: no table step, the value is zero */
    S[0x8C / 4] = 0;
    goto clearColumnFlag;

checkDirtyEnd:
    /* 0x18C2C8D0..0x18C2C8D2: the column is not past the value in [esp+0x8C] */
    if (ebx <= eax)
        goto columnFlag;                                                     /* 0x18C2C8D2 jle */

clearColumnFlag:
    B[0x13] = 0;                                                            /* 0x18C2C8D4 */

columnFlag:
    /* 0x18C2C8D9..0x18C2C8FD: the column flag from bit 0 of ebx; cl is the row-flag that the rest of the body reads */
    if ((ebx & 1) == 0)
        goto evenRow;                                                     /* 0x18C2C8DC je */
    S[0x4C / 4] = (uint32_t)ebp;
    cl = 1;
    goto setOddColumn;

evenRow:
    ecx = (int32_t)S[0xD4 / 4];
    ebp = ebp + ecx;
    cl = 0;
    S[0x4C / 4] = (uint32_t)ebp;

setOddColumn:
    /* 0x18C2C8F5..0x18C2C901: the flag at 0x18CA11F1 is cl, inverted when ebx is negative */
    if (ebx >= 0) {
        OddColumn() = cl;
    } else {
        OddColumn() = cl;
        cl = (cl == 0) ? 1 : 0;
        OddColumn() = cl;
    }

    /* 0x18C2C90A..0x18C2C92A: the value saved at [esp+0x90] is zero below the row limit */
    eax = FoggingState::Unk18CA11F4();
    S[0x90 / 4] = (uint32_t)eax;
    eax = ColumnCount();
    if (ebx < eax)
        S[0x90 / 4] = 0;

    /* 0x18C2C92A..0x18C2C95C: the tile index of this column (uses arg1 at [esp+0x104]) */
    eax = ebx - (ebx < 0 ? -1 : 0);                        /* cdq; sub eax,edx: ebx / 2 toward zero */
    edx = (int32_t)S[0xE4 / 4];                           /* 0x18C2C92F: a local, see the stack model */
    ebp = eax >> 1;
    eax = edx + ebp;                                       /* 0x18C2C93A lea eax,[edx+ebp] */
    edx = (int32_t)arg1;                                   /* 0x18C2C93D */
    eax = eax + edx + 1;                                   /* 0x18C2C944 lea eax,[eax+edx+1] */
    S[0x84 / 4] = (uint32_t)eax;
    eax = Imul(ebx, MapStride());
    eax = eax + ebp;
    eax = eax + edx;
    edx = 0;
    edx = (uint8_t)cl;
    S[0xDC / 4] = (uint32_t)eax;
    S[0x48 / 4] = (uint32_t)edx;
    edx = edx + eax;

    /* 0x18C2C96D..0x18C2C985: the tile pointer edi and the row base of the second arg */
    eax = (int32_t)S[0xF4 / 4];
    edi = eax + edx * 4;
    edx = (int32_t)arg1;                                   /* 0x18C2C977 */
    eax = edx + ebp;
    S[0x34 / 4] = (uint32_t)eax;

    /* 0x18C2C985..0x18C2C9EE: when the byte at [esp+0x13] is clear, the column offset of the view is recomputed */
    if (B[0x13] == 0) {
        ecx = (int32_t)S[0x58 / 4];
        eax = CameraWidth();                                               /* 0x18C2C991 mov eax,[0x18C39048] */
        if (ecx == eax) {
            /* 0x18C2C99A..0x18C2C9BD: edx = [0x84] + ((((S[0x50] - ecx) << 16) / [0xC0]) - 1 */
            eax = (int32_t)S[0x50 / 4];
            eax = eax - ecx;
            ecx = (int32_t)S[0x84 / 4];
            eax = (int32_t)((uint32_t)eax << 16);
            eax = eax / (int32_t)S[0xC0 / 4];              /* cdq; idiv [esp+0xC0] */
            edx = ecx + eax - 1;
            S[0x84 / 4] = (uint32_t)edx;
        } else {
            /* 0x18C2C9BF..0x18C2C9EE: the y step along the column, added to the tile pointer and the running sum */
            edx = (int32_t)S[0x50 / 4];
            eax = ecx;
            ecx = (int32_t)S[0xC0 / 4];
            eax = eax - edx;
            eax = (int32_t)((uint32_t)eax << 16);
            eax = eax / ecx;                               /* cdq; idiv ecx */
            edx = (int32_t)S[0x34 / 4];
            edx = edx + eax;
            edi = edi + eax * 4;                           /* lea edi,[edi+eax*4] */
            eax = Imul(eax, ecx);
            ecx = (int32_t)S[0x4C / 4];
            S[0x34 / 4] = (uint32_t)edx;
            ecx = ecx + eax;
            S[0x4C / 4] = (uint32_t)ecx;
        }
        cl = OddColumn();                /* 0x18C2C9EE */
    }

    /* 0x18C2C9F4..0x18C2CA16: the column parity bit xor the row flag, and |ebx| & 7 (signed fix-up) */
    B[0xC4] = (uint8_t)((((uint32_t)S[0x34 / 4] & 1u) ^ (uint32_t)cl));
    {
        int32_t absB = ebx < 0 ? (int32_t)(0u - (uint32_t)ebx) : ebx;   /* 0x18C2CA03..0x18C2CA0F */
        int32_t m = Mod8Fixup(absB);                       /* 0x18C2CA0A..0x18C2CA16 */
        S[0x14 / 4] = (uint32_t)m;
        /* 0x18C2CA1A..0x18C2CA2C: st0 = m * 0x3396C + 0x3A514 (float), stored to 0x18C76784 */
        float v = (float)m * ColumnStep() + ColumnOffset();
        ColumnTempA() = v;
        float f;
        if (cl != 0) {
            /* 0x18C2CA34..0x18C2CA5A: the row-minus-ebp value, plus 0x18C33970 */
            eax = (int32_t)S[0x34 / 4] - ebp;
            int32_t m2 = Mod8Fixup(eax);
            S[0x14 / 4] = (uint32_t)m2;
            f = (float)m2 * ColumnStep() + ColumnBase();
        } else {
            /* 0x18C2CA5C..0x18C2CA77: the same without the constant add */
            ecx = (int32_t)S[0x34 / 4] - ebp;
            int32_t m2 = Mod8Fixup(ecx);
            S[0x14 / 4] = (uint32_t)m2;
            f = (float)m2 * ColumnStep();
        }
        /* 0x18C2CA7D..0x18C2CA90: if f < 0x18C33978 then f += 0x18C3397C; f += 0x18C3A514; store 0x18C76788 */
        if (f < ColumnThreshold())
            f = f + ColumnScale();
        f = f + ColumnOffset();
        ColumnTempB() = f;
    }

    /* 0x18C2CA96..0x18C2CAB3: dl = 0 <= ebx < stride (before the increment); ebx is incremented and saved */
    ecx = MapStride();
    dl = (ebx >= 0 && ebx < ecx) ? 1 : 0;
    ebx = ebx + 1;
    S[0xF8 / 4] = (uint32_t)ebx;

    /* 0x18C2CABA..0x18C2CACA: the flag [esp+0x1B] is set for 0 <= ebx < stride, cleared otherwise */
    B[0x1B] = (ebx >= 0 && ebx < ecx) ? 1 : 0;

    /* 0x18C2CACA..0x18C2CAE2: ebx is reloaded from [esp+0x34]; al = 0 <= [0x48] + ebx < stride */
    ebx = (int32_t)S[0x34 / 4];
    eax = (int32_t)S[0x48 / 4] + ebx;
    al = (eax >= 0 && eax < ecx) ? 1 : 0;
    ebp = (int32_t)S[0x90 / 4];
    B[0x13] = al;
    CornerPhase() = ebp;                   /* 0x18C2CAEF, before the branch below */
    if (dl == 0 || al == 0)
        goto leftCornerOutside;                                    /* 0x18C2CAF5 / 0x18C2CAFB */

    /* 0x18C2CB03..0x18C2CBD5: the corner; its diffuse colour stays in ebx until the vertex writes */
    {
        const CornerSample c = CornerSample::At(edi, ebp);
        S[0x60 / 4] = (uint32_t)c.lift;
        S[0x70 / 4] = c.diffuse;
        S[0x80 / 4] = c.specular;
        S[0x30 / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xBC] = c.flagged;
        ebx = (int32_t)c.diffuse;
    }
    goto leftCornerDone;

leftCornerOutside:
    /* 0x18C2CBD7..0x18C2CBFE: the corner outside the map */
    {
        const CornerSample c = CornerSample::Outside();
        S[0x60 / 4] = (uint32_t)c.lift;
        S[0x70 / 4] = c.diffuse;
        S[0x80 / 4] = c.specular;
        S[0x30 / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xBC] = c.flagged;
        ebx = (int32_t)c.diffuse;
    }

leftCornerDone:
    /* 0x18C2CC06..0x18C2CC22: the last column sets the flag 0x18CA11F8 to 15 */
    edx = (int32_t)ColumnCount() - 1;
    eax = (int32_t)S[0xB8 / 4];
    if (eax == edx)
        CornerPhase() = 0xF;

    /* 0x18C2CC22..0x18C2CC34: the tile pointer advances by one row of the stride; the flag at [esp+0x13] picks the path */
    eax = MapStride() << 2;
    S[0x14 / 4] = (uint32_t)eax;
    edi = edi + eax;
    S[0x6C / 4] = (uint32_t)edi;
    if (B[0x13] == 0)
        return HANDOFF(CameraBlock::CornerOutsideMap);                 /* 0x18C2CC3A je */

    /* 0x18C2CC40: the path with the flag at [esp+0x1B] starts the SampleCorners blocks */
    return HANDOFF(CameraBlock::SampleCorners);
}

} // namespace engine::gfxengine::camera
