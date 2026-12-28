/*
 * DeltaBody_BeginCell.cpp - DeltaBody::BeginCell, [0x18C258C0, 0x18C25D38) of GfxEngine.dll: the start of a row and a cell
 * of the landscape delta draw (0x18C25610): the row limit, the column parity, the dirty tests of the column, the two
 * corner samples (the cell [ebp] and the cell below it) with the clearing of their dirty bit. The block leaves at
 * 0x18C25D38 (SelectFirstTexture) or at 0x18C2764F (the row limit, EmitSecondTriangle's range).
 *
 * Stack model: S[N / 4] is [esp+N] of the draw after its prologue (see DeltaBodyState.hpp). B is the byte view of S.
 * Registers: eax..esi are locals loaded from the state at the top and stored back before each return. A write to a byte
 * register (al, cl, dl, bl) keeps the upper 24 bits of its dword (SetLow8).
 *
 * Labels: each L18Cxxxxx: is the original address of the first instruction of that part; the gotos are the original
 * jumps. All variables are declared at the top, so no goto jumps over an initialisation.
 */
#include "engine/gfxengine/delta/DeltaBody.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/CellFlagTable.hpp"
#include "engine/gfxengine/DeltaRows.hpp"
#include "engine/gfxengine/FoggingState.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine::delta {

using namespace engine::gfxengine::landscape;

using landscape::Add32;
using landscape::Sub32;
using landscape::Shl32;
using landscape::Imul;
using landscape::SetLow8;
using landscape::Mod8Fixup;
using landscape::ChopToFloat;
using landscape::TileByte;

/* the low byte of a register */
static uint8_t Lo(int32_t r)
{
    return (uint8_t)(uint32_t)r;
}

/* the screen y offset of a corner as fistp qword leaves it: fild; fmul a508; fmul 33974; fmul 3345c; truncated under 0x0C7F */
static int64_t LiftOf(uint8_t height)
{
    double v = ChopToFloat((double)height * (double)MapViewGeometry::ViewWidthFloat());
    v = ChopToFloat(v * (double)landscape::ColumnFactor());
    v = ChopToFloat(v * (double)ThirtySecondScale());
    return (int64_t)v;
}

/* a store to the byte at [record + offset] of a map cell record (the original's mov byte ptr [reg+offset], al) */
static void SetTileByte(int32_t record, int offset, uint8_t v)
{
    ((uint8_t *)(uintptr_t)(uint32_t)record)[offset] = v;
}

DeltaBlock DeltaBody::BeginCell(DeltaBlock addr)
{
    DeltaBodyState &st = state_;
    uint32_t *S = st.S;                                 /* [esp+N] = S[N / 4] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);     /* byte view: [esp+N] = B[N] */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    int32_t m = 0;      /* the mod 8 values of the rows and the cells */
    int64_t cornerLift = 0;    /* the fistp qword of a corner's lift */
    double f = 0.0;     /* st0 of the x87 stack */

/* copies the registers back into st and leaves the range at target (the dispatcher runs the block there) */
#define LEAVE(target)                                                                   \
    do {                                                                                \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp;          \
        st.edi = edi; st.esi = esi;                                                     \
        return (target);                                                      \
    } while (0)

    /* the entries of this range: only the start is jumped to from outside (Prologue, 0x18C25843) */
    switch (addr) {
    case DeltaBlock::BeginCell: goto beginCell;
    default:
        /* not an entry of this range: nothing to run; the draw is reported as not drawn */
        st.result = false;
        return DeltaBlock::Done;
    }

beginCell:
    /* 0x18C258C0..0x18C258CB: the row limit [0x18C39084] + 2; a row past it leaves the range for 0x18C2764F */
    edx = Add32(DeltaRows::Max(), 2);
    if (ebx > edx)
        LEAVE(DeltaBlock::Finish);
    /* 0x18C258D1..0x18C258D4: bit 0 of the row picks the path */
    if ((ebx & 1) == 0)
        goto evenRow;

    /* 0x18C258D6..0x18C258E6: an odd row: [esp+0x60] = ((eax - (edi >> 16)) - ecx) << 16; cl = 1 */
    edi = edi >> 16;
    eax = Sub32(eax, edi);
    eax = Sub32(eax, ecx);
    ecx = SetLow8(ecx, 1);
    eax = Shl32(eax, 16);
    S[0x60 / 4] = (uint32_t)eax;
    goto setOddColumn;

evenRow:
    /* 0x18C258E8..0x18C258FB: an even row: [esp+0x60] = (((eax - (edi >> 16)) - ecx) << 16) + [esp+0xBC]; cl = 0 */
    edi = edi >> 16;
    eax = Sub32(eax, edi);
    eax = Sub32(eax, ecx);
    ecx = (int32_t)S[0xBC / 4];
    eax = Shl32(eax, 16);
    eax = Add32(eax, ecx);
    ecx = SetLow8(ecx, 0);
    S[0x60 / 4] = (uint32_t)eax;

setOddColumn:
    /* 0x18C25901..0x18C25915: the column parity [0x18CA11F1] = cl; for a negative row it is inverted */
    landscape::OddColumn() = Lo(ecx);
    if (ebx < 0) {
        ecx = SetLow8(ecx, (uint8_t)(Lo(ecx) == 0 ? 1 : 0));   /* test cl,cl; sete cl */
        landscape::OddColumn() = Lo(ecx);
    }

    /* 0x18C25916..0x18C25928: [esp+0x7C] = [0x18CA11F4], zero below the row limit [0x18C3A510] */
    eax = FoggingState::Unk18CA11F4();
    S[0x7C / 4] = (uint32_t)eax;
    eax = ColumnCount();
    if (ebx < eax)
        S[0x7C / 4] = 0;

    /* 0x18C25930..0x18C2594E: edi = (ebx - sign) >> 1 (toward zero); [esp+0xA0] = edi + [esp+0xD8] + [esp+0xE0] + 1 */
    eax = ebx;
    edx = (ebx < 0) ? -1 : 0;                           /* cdq */
    eax = Sub32(eax, edx);
    edi = eax >> 1;
    edx = (int32_t)S[0xD8 / 4];
    eax = Add32(edi, edx);
    edx = (int32_t)S[0xE0 / 4];
    eax = Add32(Add32(eax, edx), 1);
    S[0xA0 / 4] = (uint32_t)eax;

    /* 0x18C25955..0x18C25972: [esp+0x98] = stride * ebx + edi + [esp+0xE0]; [esp+0x14] = cl; edx = cl + [esp+0x98] */
    eax = landscape::MapStride();
    eax = Imul(eax, ebx);
    eax = Add32(eax, edi);
    eax = Add32(eax, edx);                              /* edx = [esp+0xE0] */
    edx = (int32_t)Lo(ecx);                             /* xor edx,edx; mov dl,cl */
    S[0x98 / 4] = (uint32_t)eax;
    S[0x14 / 4] = (uint32_t)edx;
    edx = Add32(edx, eax);

    /* 0x18C25972..0x18C2597C: ebp = [esp+0xC0] + edx * 4, the cell of this column */
    eax = (int32_t)S[0xC0 / 4];
    ebp = Add32(eax, Shl32(edx, 2));

    /* 0x18C2597C..0x18C2598C: [esp+0x40] = edi + [esp+0xE0]; [esp+0x8C] = (that & 1) xor cl */
    edx = (int32_t)S[0xE0 / 4];
    eax = Add32(edi, edx);
    S[0x40 / 4] = (uint32_t)eax;
    B[0x8C] = (uint8_t)(((uint32_t)eax & 1u) ^ (uint32_t)Lo(ecx));

    /* 0x18C25995..0x18C259A8: m = |ebx| mod 8 (the fix-up of a negative and) into [esp+0x34] */
    eax = ebx;
    edx = (ebx < 0) ? -1 : 0;                           /* cdq */
    eax = Sub32(eax ^ edx, edx);                        /* xor eax,edx; sub eax,edx */
    m = Mod8Fixup(eax);
    S[0x34 / 4] = (uint32_t)m;

    /* 0x18C259AC..0x18C259C4: st0 = m * 0x18C3396C + 0x18C3A514, chopped; stored to 0x18C76784 */
    f = ChopToFloat((double)m * (double)ColumnStep());
    f = ChopToFloat(f + (double)ColumnOffset());
    ColumnTempA() = (float)f;
    if (Lo(ecx) == 0)
        goto columnOffsetFromStep;

    /* 0x18C259C6..0x18C259EC: m2 = ([esp+0x40] - edi) mod 8 into [esp+0x34]; st0 = m2 * 0x18C3396C + 0x18C33970 */
    eax = Sub32((int32_t)S[0x40 / 4], edi);
    eax = Mod8Fixup(eax);
    S[0x34 / 4] = (uint32_t)eax;
    f = ChopToFloat((double)eax * (double)ColumnStep());
    f = ChopToFloat(f + (double)ColumnBase());
    goto wrapColumnOffset;

columnOffsetFromStep:
    /* 0x18C259EE..0x18C25A09: the same m2 without the add; ecx is the m2 of this path */
    ecx = Sub32((int32_t)S[0x40 / 4], edi);
    ecx = Mod8Fixup(ecx);
    S[0x34 / 4] = (uint32_t)ecx;
    f = ChopToFloat((double)ecx * (double)ColumnStep());

wrapColumnOffset:
    /* 0x18C25A0F..0x18C25A30: st0 < 0x18C33978 adds 0x18C3397C; then the add of 0x18C3A514; stored to 0x18C76788 */
    if (f < (double)ColumnThreshold())
        f = ChopToFloat(f + (double)ColumnScale());
    f = ChopToFloat(f + (double)ColumnOffset());
    ColumnTempB() = (float)f;

    /* 0x18C25A28..0x18C25A3E: dl = 0 <= ebx < stride (before the increment) */
    ecx = landscape::MapStride();
    edx = SetLow8(edx, (uint8_t)((ebx >= 0 && ebx < ecx) ? 1 : 0));

    /* 0x18C25A42..0x18C25A55: ebx++ is saved at [esp+0xD4]; [esp+0x11] = 0 <= ebx < stride (after the increment) */
    ebx = Add32(ebx, 1);
    S[0xD4 / 4] = (uint32_t)ebx;
    B[0x11] = (uint8_t)((ebx >= 0 && ebx < ecx) ? 1 : 0);

    /* 0x18C25A5C..0x18C25A72: cl = 0 <= [esp+0x14] + [esp+0x40] < stride */
    eax = (int32_t)S[0x14 / 4];
    edi = (int32_t)S[0x40 / 4];
    eax = Add32(eax, edi);
    ecx = SetLow8(ecx, (uint8_t)((eax >= 0 && eax < ecx) ? 1 : 0));

    /* 0x18C25A74..0x18C25A8B: [esp+0x12] = cl; [0x18CA11F8] = [esp+0x7C]; dl = 0 or cl = 0 leaves for the outside corner */
    eax = (int32_t)S[0x7C / 4];
    B[0x12] = Lo(ecx);
    CornerPhase() = eax;
    if (Lo(edx) == 0)
        goto topCornerOutside;
    if (Lo(ecx) == 0)
        goto topCornerOutside;

    /* 0x18C25A91..0x18C25A9F: the first corner of the cell [ebp]: bl = its variation byte; ecx = its light byte */
    ebx = SetLow8(ebx, TileByte(ebp, 3));
    ecx = (int32_t)TileByte(ebp, 0);                    /* the height */
    S[0x34 / 4] = (uint32_t)ecx;
    ecx = (int32_t)TileByte(ebp, 2);                    /* the light */

    /* 0x18C25AA2..0x18C25AE0: the lift (fistp qword into [esp+0xA8]); the row term of the light; the variations */
    cornerLift = LiftOf(TileByte(ebp, 0));
    eax = (int32_t)((uint32_t)ecx >> 7);                /* mov eax,ecx; shr eax,7 */
    eax = Sub32(eax, 1);                                /* dec eax */
    eax = eax & ecx;                                    /* and eax,ecx */
    ecx = ebx;                                          /* mov ecx,ebx */
    ecx = ecx & 0xff;                                   /* and ecx,0xff: the variation */
    eax = eax & 0xf;                                    /* and eax,0xf: the row term */
    esi = ecx;                                          /* mov esi,ecx */
    ecx = ecx & 7;                                      /* the variation A (low 3 bits) */
    esi = (int32_t)((uint32_t)esi >> 3);                /* shr esi,3 */
    esi = esi & 7;                                      /* the variation B (bits 3..5) */
    edi = ecx;                                          /* mov edi,ecx */
    ecx = SetLow8(ecx, (uint8_t)(esi != edi ? 1 : 0));  /* cmp esi,edi; setne cl */
    ebx = SetLow8(ebx, Lo(ebx) & 0x40);                 /* and bl,0x40 */

    /* 0x18C25AE0..0x18C25B01: [esp+0xA8] = the lift (fistp qword, the high dword in [esp+0xAC]); cl |= bl; [esp+0x27] = cl */
    S[0xA8 / 4] = (uint32_t)cornerLift;
    S[0xAC / 4] = (uint32_t)((uint64_t)cornerLift >> 32);
    edx = (int32_t)S[0xA8 / 4];                         /* mov edx,[esp+0xa8] */
    ecx = SetLow8(ecx, Lo(ecx) | Lo(ebx));              /* or cl,bl */
    B[0x27] = Lo(ecx);                                  /* mov [esp+0x27],cl */

    /* 0x18C25AF4..0x18C25B0B: ecx = the level [esp+0x7C]; [esp+0x50] = the lift; esi = B + (A + row * 8) * 8 */
    ecx = (int32_t)S[0x7C / 4];
    S[0x50 / 4] = (uint32_t)edx;
    edx = Shl32(ecx, 4);                                /* mov edx,ecx; shl edx,4 */
    edx = Add32(edx, eax);                              /* add edx,eax: level * 16 + row term */
    eax = Add32(edi, Shl32(edx, 3));                    /* lea eax,[edi+edx*8] */
    esi = Add32(esi, Shl32(eax, 3));                    /* lea esi,[esi+eax*8]: the colour index */

    /* 0x18C25B09..0x18C25B2C: the kind [ebp+1] through the table; [esp+0x64] = specular, [esp+0x70] = diffuse */
    eax = (int32_t)TileByte(ebp, 1);                    /* xor eax,eax; mov al,[ebp+1] */
    edx = (int32_t)landscape::ColourSpecular((uint32_t)esi * 8u);
    ebx = (int32_t)landscape::ColourDiffuse((uint32_t)esi * 8u);
    S[0x64 / 4] = (uint32_t)edx;
    edx = 0;                                            /* xor edx,edx */
    edx = SetLow8(edx, landscape::DrawnKindByte((uint32_t)eax));   /* mov dl,[eax+0x18c33a8c] */
    S[0x70 / 4] = (uint32_t)ebx;
    eax = edx;                                          /* mov eax,edx */
    S[0x30 / 4] = (uint32_t)eax;                        /* the kind of the first corner */

    /* 0x18C25B32..0x18C25B3E: [esp+0x90] = light & 0x40 != 0 */
    edx = SetLow8(edx, TileByte(ebp, 2));               /* mov dl,[ebp+2] */
    edx = SetLow8(edx, (uint8_t)((Lo(edx) & 0x40) != 0 ? 1 : 0));   /* test dl,0x40; seta dl */
    B[0x90] = Lo(edx);
    if (eax == 0x1C)
        goto adjustTopTile1C;
    if (eax != 0x1D)
        goto clearTopCornerBit;

adjustTopTile1C:
    /* 0x18C25B4C..0x18C25B76: Dirt and DirtStony are drawn as Grass where the table by level and variation says so */
    eax = (int32_t)TileByte(ebp, 3);                    /* xor eax,eax; mov al,[ebp+3] */
    edx = eax;                                          /* mov edx,eax */
    edx = edx & 7;                                      /* the variation A */
    ecx = Shl32(ecx, 7);                                /* ecx = the level << 7 */
    eax = (int32_t)((uint32_t)eax >> 3);                /* shr eax,3 */
    eax = eax & 7;                                      /* the variation B */
    edx = Add32(edx, ecx);                              /* add edx,ecx */
    eax = Add32(eax, Shl32(edx, 3));                    /* lea eax,[eax+edx*8] */
    ecx = (int32_t)CellFlagTable::EntryWord((uint32_t)eax * 8u);
    ecx = ecx & 0xff;
    if ((int32_t)ecx > 0x3B)
        goto clearTopCornerBit;
    S[0x30 / 4] = 0x10;

clearTopCornerBit:
    /* 0x18C25B7E..0x18C25B94: cl = [esp+0x12]; bit 6 of byte 3 of the cell is cleared (the dirty bit); esi = VertexEnd */
    eax = SetLow8(eax, TileByte(ebp, 3));               /* mov al,[ebp+3] */
    ecx = SetLow8(ecx, B[0x12]);                        /* mov cl,[esp+0x12] */
    eax = SetLow8(eax, Lo(eax) & 0xBF);                 /* and al,0xbf */
    SetTileByte(ebp, 3, Lo(eax));                       /* mov [ebp+3],al */
    esi = (int32_t)landscape::VertexEnd();                         /* mov esi,[0x18ca11d8] */
    edi = (int32_t)S[0x30 / 4];                         /* mov edi,[esp+0x30] */
    goto checkLastColumn;

topCornerOutside:
    /* 0x18C25B96..0x18C25BC6: the first corner outside the map: the colours of 0x18C76B9C / 0x18C76BDC, kind 7 */
    ebx = landscape::SampleA();
    edx = landscape::SampleB();
    edi = 7;
    S[0x50 / 4] = 0;
    S[0x30 / 4] = (uint32_t)edi;
    S[0x70 / 4] = (uint32_t)ebx;
    S[0x64 / 4] = (uint32_t)edx;
    B[0x27] = 0;
    B[0x90] = 0;

checkLastColumn:
    /* 0x18C25BC8..0x18C25BD9: the row's last column ([esp+0x80] == [0x18C3A510] - 1) sets [0x18CA11F8] to 15 */
    eax = ColumnCount();
    edx = (int32_t)S[0x80 / 4];
    eax = Sub32(eax, 1);
    if (edx != eax)
        goto sampleBottomCorner;
    CornerPhase() = 0xF;

sampleBottomCorner:
    /* 0x18C25BE3..0x18C25BFB: eax = ebp + stride * 4 (the cell below); the second corner needs cl and [esp+0x11] */
    edx = landscape::MapStride();
    eax = Add32(ebp, Shl32(edx, 2));                    /* lea eax,[ebp+edx*4] */
    if (Lo(ecx) == 0)
        goto bottomCornerOutside;
    ecx = SetLow8(ecx, B[0x11]);                        /* mov cl,[esp+0x11] */
    if (Lo(ecx) == 0)
        goto bottomCornerOutside;

    /* 0x18C25C01..0x18C25C2F: the second corner (the cell [eax]): the height, the light and the row term */
    ecx = (int32_t)TileByte(eax, 0);                    /* xor ecx,ecx; mov cl,[eax] */
    S[0x34 / 4] = (uint32_t)ecx;
    ecx = (int32_t)TileByte(eax, 2);                    /* mov cl,[eax+2] */
    esi = ecx;                                          /* mov esi,ecx */
    cornerLift = LiftOf(TileByte(eax, 0));                     /* fild; fmul a508; fmul 33974; and esi (below); fmul 3345c */
    esi = (int32_t)((uint32_t)esi >> 7);                /* shr esi,7 */
    esi = Sub32(esi, 1);                                /* dec esi */
    esi = esi & ecx;                                    /* and esi,ecx */
    esi = esi & 0xF;                                    /* and esi,0xf */

    /* 0x18C25C36..0x18C25C5B: [esp+0xA8] = the lift; [esp+0x44] = its low dword; the variation A and B of the second cell */
    S[0xA8 / 4] = (uint32_t)cornerLift;
    S[0xAC / 4] = (uint32_t)((uint64_t)cornerLift >> 32);
    edx = (int32_t)S[0xA8 / 4];                         /* mov edx,[esp+0xa8] */
    S[0x44 / 4] = (uint32_t)edx;                        /* mov [esp+0x44],edx */
    edx = SetLow8(edx, TileByte(eax, 3));               /* mov dl,[eax+3] */
    ecx = edx & 0xff;                                   /* mov ecx,edx; and ecx,0xff */
    edi = ecx;                                          /* mov edi,ecx */
    ecx = ecx & 7;                                      /* the variation A */
    edi = (int32_t)((uint32_t)edi >> 3);                /* shr edi,3 */
    edi = edi & 7;                                      /* the variation B */
    ebp = ecx;                                          /* mov ebp,ecx: ebp is A from here on */
    ecx = SetLow8(ecx, (uint8_t)(edi != ebp ? 1 : 0));  /* cmp edi,ebp; setne cl */
    edx = SetLow8(edx, Lo(edx) & 0x40);                 /* and dl,0x40 */
    ecx = SetLow8(ecx, Lo(ecx) | Lo(edx));              /* or cl,dl */

    /* 0x18C25C63..0x18C25C78: [esp+0x12] = cl; the colour index of the second corner in edi */
    edx = CornerPhase();                /* mov edx,[0x18ca11f8] */
    B[0x12] = Lo(ecx);                                  /* mov [esp+0x12],cl */
    ecx = Shl32(edx, 4);                                /* mov ecx,edx; shl ecx,4 */
    ecx = Add32(ecx, esi);                              /* add ecx,esi */
    ecx = Add32(ebp, Shl32(ecx, 3));                    /* lea ecx,[ebp+ecx*8] */
    edi = Add32(edi, Shl32(ecx, 3));                    /* lea edi,[edi+ecx*8] */

    /* 0x18C25C7B..0x18C25C8D: [esp+0x78] = diffuse, [esp+0x74] = specular of the second corner */
    ecx = (int32_t)landscape::ColourDiffuse((uint32_t)edi * 8u);
    S[0x78 / 4] = (uint32_t)ecx;
    ecx = (int32_t)landscape::ColourSpecular((uint32_t)edi * 8u);
    S[0x74 / 4] = (uint32_t)ecx;

    /* 0x18C25C91..0x18C25CAF: the kind of the second cell [eax+1] through the table (esi); its flag [esp+0x9C] */
    ecx = 0;                                            /* xor ecx,ecx */
    ecx = (int32_t)TileByte(eax, 1);                    /* mov cl,[eax+1] */
    esi = ecx;                                          /* mov esi,ecx */
    ecx = 0;                                            /* xor ecx,ecx */
    ecx = (int32_t)landscape::DrawnKindByte((uint32_t)esi);   /* mov cl,[esi+0x18c33a8c] */
    esi = ecx;                                          /* mov esi,ecx */
    S[0x58 / 4] = (uint32_t)esi;                        /* mov [esp+0x58],esi */
    ecx = SetLow8(ecx, TileByte(eax, 2));               /* mov cl,[eax+2] */
    ecx = SetLow8(ecx, (uint8_t)((Lo(ecx) & 0x40) != 0 ? 1 : 0));  /* test cl,0x40; seta cl */
    B[0x9C] = Lo(ecx);                                  /* mov [esp+0x9c],cl */
    if (esi == 0x1C)
        goto adjustBottomTile1C;
    if (esi != 0x1D)
        goto clearBottomCornerBit;

adjustBottomTile1C:
    /* 0x18C25CC0..0x18C25CEA: the dirt test of the second corner (index by level and variation) */
    ecx = 0;                                            /* xor ecx,ecx */
    ecx = (int32_t)TileByte(eax, 3);                    /* mov cl,[eax+3] */
    esi = ecx;                                          /* mov esi,ecx */
    esi = esi & 7;                                      /* the variation A */
    edx = Shl32(edx, 7);                                /* shl edx,7: edx = level << 7 */
    ecx = (int32_t)((uint32_t)ecx >> 3);                /* shr ecx,3 */
    esi = Add32(esi, edx);                              /* add esi,edx */
    ecx = ecx & 7;                                      /* the variation B */
    edx = Add32(ecx, Shl32(esi, 3));                    /* lea edx,[ecx+esi*8] */
    ecx = (int32_t)CellFlagTable::EntryWord((uint32_t)edx * 8u);
    ecx = ecx & 0xff;
    if ((int32_t)ecx > 0x3B)
        goto clearBottomCornerBit;
    S[0x58 / 4] = 0x10;

clearBottomCornerBit:
    /* 0x18C25CF2..0x18C25D05: bit 6 of byte 3 of the second cell is cleared; esi = VertexEnd; edi = the first kind */
    ecx = SetLow8(ecx, TileByte(eax, 3));               /* mov cl,[eax+3] */
    ecx = SetLow8(ecx, Lo(ecx) & 0xBF);                 /* and cl,0xbf */
    SetTileByte(eax, 3, Lo(ecx));                       /* mov [eax+3],cl */
    esi = (int32_t)landscape::VertexEnd();                         /* mov esi,[0x18ca11d8] */
    edi = (int32_t)S[0x30 / 4];                         /* mov edi,[esp+0x30] */
    LEAVE(DeltaBlock::SelectFirstTexture);

bottomCornerOutside:
    /* 0x18C25D07..0x18C25D2F: the second corner outside the map: 0x18C76B9C / 0x18C76BDC; its flags are 0 */
    edx = landscape::SampleA();
    ecx = landscape::SampleB();
    S[0x44 / 4] = 0;
    S[0x58 / 4] = 7;
    S[0x78 / 4] = (uint32_t)edx;
    S[0x74 / 4] = (uint32_t)ecx;
    B[0x12] = 0;
    B[0x9C] = 0;

    /* 0x18C25D38: the next block, SelectFirstTexture */
    LEAVE(DeltaBlock::SelectFirstTexture);

#undef LEAVE
}

} // namespace engine::gfxengine::delta
