/*
 * DeltaBody_SelectFirstTexture.cpp - the landscape delta draw block SelectFirstTexture, 0x18C25D38..0x18C263A4 (see DeltaBody.hpp).
 *
 * Ported: every instruction of 0x18C25D38..0x18C263A3. Block starts entered from outside the range: 0x18C25D38 (from
 * BeginCell at 0x18C25D05) and 0x18C25D52 (a jl from EmitSecondTriangle at 0x18C27603). Nothing else outside jumps in.
 *
 * Exits: the range returns the target of a jump or fall-through out of it: 0x18C27609, 0x18C26AC3, 0x18C267A1,
 * 0x18C264D4, 0x18C264CA, 0x18C26420 and 0x18C263A4 (the fall-through into EmitFirstTriangle). The range has no ret.
 *
 * Calls:
 *   TextureBatch::SelectFirst(self, index): thiscall, one stack argument, `ret 4`. self is [0x18C664F4] (ecx), index is
 *     edi (0x18C2614D) or 0x1D (0x18C261AE).
 *   TileTriple::Resolve(p1, p2, p3, p4, sel, out): cdecl, six arguments. The pushes at 0x18C2630C..0x18C26326 give
 *     p1 = [esp+30], p2 = [esp+58], p3 = [esp+2c], p4 = byte 0x18CA11F0, sel = 0, out = [esp+1c] (the offsets are the
 *     levels after the four prologue pushes; the add esp,0x18 at 0x18C26331 is the cdecl cleanup, not modelled).
 *   Registers the callees clobber (eax, ecx, edx) are not modelled: after 0x18C278C0 the port keeps the values it had;
 *     after 0x18C2BE80 eax is the callee's return value with its low byte replaced by the flag byte, as the original
 *     leaves it, and ecx and edx keep their values from before the call.
 *
 * Byte registers: DeltaBodyState has no byte fields, so al, cl and dl are the low bytes of eax, ecx and edx (SetLow8).
 *
 * Labels: each `L18Cxxxxx:` is the original address of the block that follows it; the gotos are the original jumps.
 * Every local is declared at the top, so no goto jumps over an initialisation.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/delta/DeltaBody.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/CellFlagTable.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"
#include "engine/gfxengine/landscape/TileTriple.hpp"
#include "engine/gfxengine/LandscapeColourRamps.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine::delta {

namespace {

using landscape::Add32;
using landscape::Sub32;
using landscape::Shl32;
using landscape::SetLow8;
using landscape::ChopToFloat;
using landscape::TileTriple;
using landscape::TextureBatch;
using landscape::MapStride;
using landscape::OddColumn;
using landscape::TextureSlotBias;
using landscape::VertexEnd;

/* the byte at an address of the original (a map cell record or a table) */
inline uint8_t &Byte(uint32_t address) { return *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(address)); }

/* the fild / fmul / fmul / fmul chain of a height under control word 0x0C7F (as CornerSample::Lift, but not truncated to
 * an int yet): each product is cut to single precision */
inline double LiftScale(int32_t value)
{
    double product = ChopToFloat(static_cast<double>(value) * static_cast<double>(MapViewGeometry::ViewWidthFloat()));
    product = ChopToFloat(product * static_cast<double>(landscape::ColumnFactor()));
    return ChopToFloat(product * static_cast<double>(ThirtySecondScale()));
}

/* fistp qword: the truncated 64-bit integer of value goes to [esp+off] (low dword) and [esp+off+4] (high dword) */
inline void StoreQword(uint32_t *S, uint32_t off, double value)
{
    const uint64_t q = static_cast<uint64_t>(static_cast<int64_t>(value));
    S[off / 4] = static_cast<uint32_t>(q);
    S[off / 4 + 1] = static_cast<uint32_t>(q >> 32);
}

} // namespace

/* 0x18C25D38..0x18C263A3. Returns the address to run next (a block of another range), or 0 when the draw returns. */
DeltaBlock DeltaBody::SelectFirstTexture(DeltaBlock addr)
{
    DeltaBodyState &st = state_;
    /* the registers of the original at the entry of the block */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint32_t *S = st.S;                                    /* S[N / 4] is [esp+N] at the level of the block */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);        /* byte view: B[N] is [esp+N] */

    /* temporaries, declared up front for the gotos */
    uint8_t cl = 0;                                        /* the byte register cl where a flag is computed into it */
    double liftValue = 0.0;                                        /* the value of an fistp */
    GfxDevice *device = nullptr;                           /* the device of a TextureBatch call */
    uint32_t ret = 0;                                      /* the return of TileTriple::Resolve */

/* copies the registers back into st and returns the address to run next */
#define EXIT_TO(target)                                                                 \
    do {                                                                                \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp;           \
        st.edi = edi; st.esi = esi;                                                     \
        return (target);                                                      \
    } while (0)

    /* the block starts entered from outside the range; the others are reached only by the jumps inside it */
    switch (addr) {
    case DeltaBlock::SelectFirstTexture: goto selectFirstTexture;
    case DeltaBlock::FirstTextureRowCheck: goto rowCheck;
    case DeltaBlock::FirstTextureCursor: goto firstTextureCursor;
    default:
        /* no other address starts a block of this range */
        st.result = false;
        return DeltaBlock::Done;
    }

selectFirstTexture:
    /* 0x18C25D38..0x18C25D4C: the column counter [esp+40] against the limit [esp+a0] */
    ecx = (int32_t)S[0x40 / 4];                            /* mov ecx,[esp+40] */
    edx = (int32_t)S[0xA0 / 4];                            /* mov edx,[esp+a0] */
    S[0x88 / 4] = (uint32_t)ecx;                           /* mov [esp+88],ecx */
    if (ecx >= edx)
        EXIT_TO(DeltaBlock::ColumnTail);                               /* cmp ecx,edx; jge */

rowCheck:
    /* 0x18C25D52..0x18C25D6C: [esp+3b] is set when [esp+80] is in 0..MapStride-1 */
    ecx = (int32_t)S[0x80 / 4];                            /* mov ecx,[esp+80] */
    if (ecx >= 0)
        edx = MapStride();                                 /* test ecx,ecx; jl; mov edx,[0x18ca07f8] */
    B[0x3B] = (ecx >= 0 && ecx < edx) ? 1 : 0;             /* mov byte [esp+3b],1 / 0 */

    /* 0x18C25D71..0x18C25D8B: the same for [esp+d4] into [esp+11] */
    ecx = (int32_t)S[0xD4 / 4];                            /* mov ecx,[esp+d4] */
    if (ecx >= 0)
        edx = MapStride();                                 /* test ecx,ecx; jl; mov edx,[0x18ca07f8] */
    B[0x11] = (ecx >= 0 && ecx < edx) ? 1 : 0;             /* mov byte [esp+11],1 / 0 */

    /* 0x18C25D90..0x18C25DB5: cl = 1 when the column [esp+88] + OddColumn() + 1 is in 0..MapStride-1 */
    ecx = (int32_t)S[0x88 / 4];                            /* mov ecx,[esp+88] */
    edx = 0;                                               /* xor edx,edx */
    edx = Byte((GFX_ADDR(S4R_landscapeState) + 0x29));                               /* mov dl,[0x18ca11f1] (OddColumn) */
    ecx = Add32(Add32(edx, ecx), 1);                       /* lea ecx,[edx+ecx+1] */
    cl = (ecx >= 0 && ecx < MapStride()) ? 1 : 0;          /* test ecx,ecx; jl; cmp ecx,[stride]; jge; mov cl,1 / xor cl,cl */
    ecx = SetLow8(ecx, cl);

    /* 0x18C25DB5..0x18C25DDD: the flag is kept; the last row (edx = [0x18c3a510] - 1) of the map sets [0x18ca11f8] */
    edx = Sub32(landscape::ColumnCount(), 1);         /* mov edx,[0x18c3a510]; dec edx */
    ebp = (int32_t)S[0x80 / 4];                            /* mov ebp,[esp+80] */
    B[0x13] = cl;                                          /* mov [esp+13],cl */
    if (ebp == edx)
        landscape::CornerPhase() = 0xF;               /* cmp ebp,edx; jne; mov dword [0x18ca11f8],0xf */
    eax = Add32(eax, 4);                                   /* add eax,4 */
    if (cl == 0)
        goto rightCornerOutside;                                    /* test cl,cl; je 0x18c25ef2 */

    /* 0x18C25DE0..0x18C25DEA: [esp+11] must be set too */
    ecx = SetLow8(ecx, B[0x11]);                           /* mov cl,[esp+11] */
    if (static_cast<uint8_t>(ecx) == 0)
        goto rightCornerOutside;                                    /* test cl,cl; je 0x18c25ef2 */

    /* 0x18C25DEC..0x18C25E8D: the first corner: its lift (into [esp+40]), its colour, its drawn kind (into [esp+2c]) */
    ecx = (int32_t)Byte((uint32_t)eax);                    /* xor ecx; mov cl,[eax] */
    S[0x34 / 4] = (uint32_t)ecx;                           /* mov [esp+34],ecx */
    ecx = (int32_t)Byte((uint32_t)eax + 2);                /* xor ecx; mov cl,[eax+2] */
    esi = ecx;                                             /* mov esi,ecx */
    liftValue = LiftScale((int32_t)S[0x34 / 4]);                   /* fild [esp+34]; fmul; fmul; fmul */
    esi = (int32_t)((((uint32_t)esi >> 7) - 1u));          /* shr esi,7; dec esi */
    esi &= ecx;                                            /* and esi,ecx */
    esi &= 0xF;                                            /* and esi,0xf */
    StoreQword(S, 0xA8, liftValue);                                /* fistp qword [esp+a8] */
    edx = (int32_t)S[0xA8 / 4];                            /* mov edx,[esp+a8] */
    S[0x40 / 4] = (uint32_t)edx;                           /* mov [esp+40],edx */
    edx = SetLow8(edx, Byte((uint32_t)eax + 3));           /* mov dl,[eax+3] */
    ecx = edx & 0xFF;                                      /* mov ecx,edx; and ecx,0xff */
    ebp = ecx;                                             /* mov ebp,ecx */
    ecx &= 7;                                              /* and ecx,7 */
    ebp = (int32_t)(((uint32_t)ebp >> 3) & 7u);            /* shr ebp,3; and ebp,7 */
    edi = ecx;                                             /* mov edi,ecx */
    cl = (ebp != edi) ? 1 : 0;                             /* cmp ebp,edi; setne cl */
    edx = SetLow8(edx, static_cast<uint8_t>(edx & 0x40));  /* and dl,0x40 */
    cl = static_cast<uint8_t>(cl | static_cast<uint8_t>(edx));   /* or cl,dl */
    ecx = SetLow8(ecx, cl);
    B[0x11] = cl;                                          /* mov [esp+11],cl */
    ecx = landscape::CornerPhase();                   /* mov ecx,[0x18ca11f8] */
    ecx = Shl32(ecx, 4);                                   /* shl ecx,4 */
    ecx = Add32(ecx, esi);                                 /* add ecx,esi */
    edx = Add32(edi, Shl32(ecx, 3));                       /* lea edx,[edi+ecx*8] */
    ebp = Add32(ebp, Shl32(edx, 3));                       /* lea ebp,[ebp+edx*8] */
    ecx = (int32_t)landscape::ColourDiffuse(static_cast<uint32_t>(ebp) * 8u);   /* mov ecx,[ebp*8+0x18c783dc] */
    edx = (int32_t)landscape::ColourSpecular(static_cast<uint32_t>(ebp) * 8u);   /* mov edx,[ebp*8+0x18c783e0] */
    S[0x4C / 4] = (uint32_t)ecx;                           /* mov [esp+4c],ecx */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (int32_t)Byte((uint32_t)eax + 1);                /* mov cl,[eax+1] */
    S[0x54 / 4] = (uint32_t)edx;                           /* mov [esp+54],edx */
    edx = 0;                                               /* xor edx,edx */
    edx = (int32_t)landscape::DrawnKindByte(static_cast<uint32_t>(ecx));   /* mov dl,[ecx+0x18c33a8c] */
    ecx = edx;                                             /* mov ecx,edx */
    S[0x2C / 4] = (uint32_t)ecx;                           /* mov [esp+2c],ecx */
    edx = SetLow8(edx, Byte((uint32_t)eax + 2));           /* mov dl,[eax+2] */
    B[0x94] = (edx & 0x40) != 0 ? 1 : 0;                   /* test dl,0x40; seta [esp+94] */
    if (ecx == 0x1C)
        goto adjustRightTile1C;                                    /* cmp ecx,0x1c; je 0x18c25ea5 */
    if (ecx != 0x1D)
        goto clearRightCornerBit;                                    /* cmp ecx,0x1d; jne 0x18c25edd */

adjustRightTile1C:
    /* 0x18C25EA5..0x18C25ED9: the drawn kind is 0x1C or 0x1D: its shade is 0x10 when the table entry is at most 0x3B */
    edx = landscape::CornerPhase();                   /* mov edx,[0x18ca11f8] */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (int32_t)Byte((uint32_t)eax + 3);                /* mov cl,[eax+3] */
    esi = ecx & 7;                                         /* mov esi,ecx; and esi,7 */
    edx = Shl32(edx, 7);                                   /* shl edx,7 */
    ecx = (int32_t)((uint32_t)ecx >> 3);                   /* shr ecx,3 */
    esi = Add32(esi, edx);                                 /* add esi,edx */
    ecx &= 7;                                              /* and ecx,7 */
    ecx = Add32(ecx, Shl32(esi, 3));                       /* lea ecx,[ecx+esi*8] */
    edx = (int32_t)(CellFlagTable::EntryWord(static_cast<uint32_t>(ecx) * 8u) & 0xFFu);   /* mov edx,[ecx*8+0x18c793dc]; and edx,0xff */
    if (edx > 0x3B)
        goto clearRightCornerBit;                                    /* cmp edx,0x3b; jg 0x18c25edd */
    S[0x2C / 4] = 0x10;                                    /* mov dword [esp+2c],0x10 */

clearRightCornerBit:
    /* 0x18C25EDD..0x18C25EEC: clears bit 6 of the cell's byte 3 (the flag of the corner), then the batch state */
    cl = static_cast<uint8_t>(Byte((uint32_t)eax + 3) & 0xBF);   /* mov cl,[eax+3]; and cl,0xbf */
    Byte((uint32_t)eax + 3) = cl;                          /* mov [eax+3],cl */
    ecx = SetLow8(ecx, cl);
    esi = (int32_t)VertexEnd();                            /* mov esi,[0x18ca11d8] */
    edi = (int32_t)S[0x30 / 4];                            /* mov edi,[esp+30] */
    goto sampleLowerCorner;                                        /* jmp 0x18c25f23 */

rightCornerOutside:
    /* 0x18C25EF2..0x18C25F1B: no corner: the outside corner (lift 0, the two colours of the table, drawn kind 7) */
    ecx = (int32_t)LandscapeColourRamps::Ramp04First();         /* mov ecx,[0x18c76b9c] */
    edx = (int32_t)LandscapeColourRamps::Ramp44First();         /* mov edx,[0x18c76bdc] */
    S[0x40 / 4] = 0;                                       /* mov dword [esp+40],0 */
    S[0x2C / 4] = 7;                                       /* mov dword [esp+2c],7 */
    S[0x4C / 4] = (uint32_t)ecx;                           /* mov [esp+4c],ecx */
    S[0x54 / 4] = (uint32_t)edx;                           /* mov [esp+54],edx */
    B[0x11] = 0;                                           /* mov byte [esp+11],0 */
    B[0x94] = 0;                                           /* mov byte [esp+94],0 */

sampleLowerCorner:
    /* 0x18C25F23..0x18C25F40: the row above (eax - 4 * MapStride) is the pointer [esp+34]; [esp+13] picks the corner */
    ecx = (int32_t)S[0x2C / 4];                            /* mov ecx,[esp+2c] */
    edx = (int32_t)S[0x7C / 4];                            /* mov edx,[esp+7c] */
    S[0xA8 / 4] = (uint32_t)ecx;                           /* mov [esp+a8],ecx */
    ecx = MapStride();                                     /* mov ecx,[0x18ca07f8] */
    ecx = (int32_t)(0u - static_cast<uint32_t>(ecx));      /* neg ecx */
    landscape::CornerPhase() = edx;                   /* mov [0x18ca11f8],edx */
    edx = Add32(eax, Shl32(ecx, 2));                       /* lea edx,[eax+ecx*4] */
    eax = SetLow8(eax, B[0x13]);                           /* mov al,[esp+13] */
    S[0x34 / 4] = (uint32_t)edx;                           /* mov [esp+34],edx */
    if (static_cast<uint8_t>(eax) == 0)
        goto lowerCornerOutside;                                    /* test al,al; je 0x18c26069 */
    eax = SetLow8(eax, B[0x3B]);                           /* mov al,[esp+3b] */
    if (static_cast<uint8_t>(eax) == 0)
        goto lowerCornerOutside;                                    /* test al,al; je 0x18c26069 */

    /* 0x18C25F5F..0x18C2601D: both flags set: the corner of the row above (its lift, colours, kind) */
    eax = 0;                                               /* xor eax,eax */
    ebp = (int32_t)S[0x7C / 4];                            /* mov ebp,[esp+7c] */
    eax = (int32_t)Byte((uint32_t)edx);                    /* mov al,[edx] */
    S[0x14 / 4] = (uint32_t)eax;                           /* mov [esp+14],eax */
    StoreQword(S, 0xCC, LiftScale(eax));                   /* fild [esp+14]; fmul; fmul; fmul; fistp qword [esp+cc] */
    ecx = (int32_t)S[0xCC / 4];                            /* mov ecx,[esp+cc] */
    S[0x84 / 4] = (uint32_t)ecx;                           /* mov [esp+84],ecx */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (int32_t)Byte((uint32_t)edx + 2);                /* mov cl,[edx+2] */
    edx = SetLow8(edx, Byte((uint32_t)edx + 3));           /* mov dl,[edx+3] */
    eax = (int32_t)(((((uint32_t)ecx >> 7) - 1u) & static_cast<uint32_t>(ecx)) & 0xFu);   /* shr eax,7; dec; and; and 0xf */
    ecx = edx & 0xFF;                                      /* mov ecx,edx; and ecx,0xff */
    esi = ecx;                                             /* mov esi,ecx */
    ecx &= 7;                                              /* and ecx,7 */
    esi = (int32_t)(((uint32_t)esi >> 3) & 7u);            /* shr esi,3; and esi,7 */
    edi = ecx;                                             /* mov edi,ecx */
    cl = (esi != edi) ? 1 : 0;                             /* cmp esi,edi; setne cl */
    edx = SetLow8(edx, static_cast<uint8_t>(edx & 0x40));  /* and dl,0x40 */
    cl = static_cast<uint8_t>(cl | static_cast<uint8_t>(edx));   /* or cl,dl */
    ecx = SetLow8(ecx, cl);
    edx = Shl32(ebp, 4);                                   /* mov edx,ebp; shl edx,4 */
    edx = Add32(edx, eax);                                 /* add edx,eax */
    B[0x13] = cl;                                          /* mov [esp+13],cl */
    eax = Add32(edi, Shl32(edx, 3));                       /* lea eax,[edi+edx*8] */
    esi = Add32(esi, Shl32(eax, 3));                       /* lea esi,[esi+eax*8] */
    eax = (int32_t)S[0x34 / 4];                            /* mov eax,[esp+34] */
    ecx = (int32_t)landscape::ColourDiffuse(static_cast<uint32_t>(esi) * 8u);   /* mov ecx,[esi*8+0x18c783dc] */
    edx = (int32_t)landscape::ColourSpecular(static_cast<uint32_t>(esi) * 8u);   /* mov edx,[esi*8+0x18c783e0] */
    S[0x68 / 4] = (uint32_t)ecx;                           /* mov [esp+68],ecx */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (int32_t)Byte((uint32_t)eax + 1);                /* mov cl,[eax+1] */
    S[0x5C / 4] = (uint32_t)edx;                           /* mov [esp+5c],edx */
    edx = 0;                                               /* xor edx,edx */
    edx = (int32_t)landscape::DrawnKindByte(static_cast<uint32_t>(ecx));   /* mov dl,[ecx+0x18c33a8c] */
    ecx = edx;                                             /* mov ecx,edx */
    S[0x48 / 4] = (uint32_t)ecx;                           /* mov [esp+48],ecx */
    edx = SetLow8(edx, Byte((uint32_t)eax + 2));           /* mov dl,[eax+2] */
    B[0xB0] = (edx & 0x40) != 0 ? 1 : 0;                   /* test dl,0x40; seta [esp+b0] */
    if (ecx == 0x1C)
        goto adjustLowerTile1C;                                    /* cmp ecx,0x1c; je 0x18c2601e */
    if (ecx != 0x1D)
        goto clearLowerCornerBit;                                    /* cmp ecx,0x1d; jne 0x18c26050 */

adjustLowerTile1C:
    /* 0x18C2601E..0x18C2604E: the same shade test for the row above; its shade is 0x10 when the entry is at most 0x3B */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (int32_t)Byte((uint32_t)eax + 3);                /* mov cl,[eax+3] */
    edx = ecx;                                             /* mov edx,ecx */
    edx &= 7;                                              /* and edx,7 */
    ebp = Shl32(ebp, 7);                                   /* shl ebp,7 */
    ecx = (int32_t)((uint32_t)ecx >> 3);                   /* shr ecx,3 */
    edx = Add32(edx, ebp);                                 /* add edx,ebp */
    ecx &= 7;                                              /* and ecx,7 */
    ecx = Add32(ecx, Shl32(edx, 3));                       /* lea ecx,[ecx+edx*8] */
    edx = (int32_t)(CellFlagTable::EntryWord(static_cast<uint32_t>(ecx) * 8u) & 0xFFu);   /* mov edx,[ecx*8+0x18c793dc]; and edx,0xff */
    if (edx > 0x3B)
        goto clearLowerCornerBit;                                    /* cmp edx,0x3b; jg 0x18c26050 */
    S[0x48 / 4] = 0x10;                                    /* mov dword [esp+48],0x10 */

clearLowerCornerBit:
    /* 0x18C26050..0x18C26067: the same flag clearing for the row above, then the batch state */
    cl = static_cast<uint8_t>(Byte((uint32_t)eax + 3) & 0xBF);   /* mov cl,[eax+3]; and cl,0xbf */
    Byte((uint32_t)eax + 3) = cl;                          /* mov [eax+3],cl */
    esi = (int32_t)VertexEnd();                            /* mov esi,[0x18ca11d8] */
    edi = (int32_t)S[0x30 / 4];                            /* mov edi,[esp+30] */
    ecx = (int32_t)S[0x48 / 4];                            /* mov ecx,[esp+48] */
    goto checkBottomClip;                                        /* jmp 0x18c2609d */

lowerCornerOutside:
    /* 0x18C26069..0x18C2609B: a flag is clear: the outside corner of the row above */
    eax = (int32_t)LandscapeColourRamps::Ramp04First();         /* mov eax,[0x18c76b9c] */
    edx = (int32_t)LandscapeColourRamps::Ramp44First();         /* mov edx,[0x18c76bdc] */
    ecx = 7;                                               /* mov ecx,7 */
    S[0x84 / 4] = 0;                                       /* mov dword [esp+84],0 */
    S[0x48 / 4] = (uint32_t)ecx;                           /* mov [esp+48],ecx */
    S[0x68 / 4] = (uint32_t)eax;                           /* mov [esp+68],eax */
    S[0x5C / 4] = (uint32_t)edx;                           /* mov [esp+5c],edx */
    B[0x13] = 0;                                           /* mov byte [esp+13],0 */
    B[0xB0] = 0;                                           /* mov byte [esp+b0],0 */

checkBottomClip:
    /* 0x18C2609D..0x18C260C5: the column against [esp+bc] (the index of the triangle's end) */
    eax = (int32_t)S[0x60 / 4];                            /* mov eax,[esp+60] */
    edx = (int32_t)S[0xBC / 4];                            /* mov edx,[esp+bc] */
    ebp = (int32_t)S[0x8C / 4];                            /* mov ebp,[esp+8c] */
    S[0xCC / 4] = (uint32_t)ecx;                           /* mov [esp+cc],ecx */
    if (eax != edx)
        goto classifyTiles;                                    /* cmp eax,edx; jne 0x18c260c7 */
    eax = SetLow8(eax, OddColumn());                       /* mov al,[0x18ca11f1] */
    if (static_cast<uint8_t>(eax) == 0)
        EXIT_TO(DeltaBlock::SecondTextureFromFirstTriangle);                               /* test al,al; je 0x18c26ac3 */

classifyTiles:
    /* 0x18C260C7..0x18C260E1: the row [esp+3c] (sar 16) minus [esp+50] against the view height */
    edx = (int32_t)S[0x3C / 4];                            /* mov edx,[esp+3c] */
    eax = (int32_t)S[0x50 / 4];                            /* mov eax,[esp+50] */
    edx = (int32_t)edx >> 16;                              /* sar edx,0x10 */
    edx = Sub32(edx, eax);                                 /* sub edx,eax */
    eax = (int32_t)RenderConfig().height;                  /* mov eax,[0x18c38fdc] */
    if (edx > eax)
        EXIT_TO(DeltaBlock::SecondTextureFromFirstTriangle);                               /* cmp edx,eax; jg 0x18c26ac3 */

    /* 0x18C260E1..0x18C260F1: the flags [esp+11], [esp+12] and [esp+27] must not all be clear */
    eax = SetLow8(eax, B[0x11]);                           /* mov al,[esp+11] */
    edx = SetLow8(edx, B[0x12]);                           /* mov dl,[esp+12] */
    eax = SetLow8(eax, static_cast<uint8_t>(eax | edx));   /* or al,dl */
    edx = SetLow8(edx, B[0x27]);                           /* mov dl,[esp+27] */
    eax = SetLow8(eax, static_cast<uint8_t>(eax | edx));   /* or al,dl */
    if (static_cast<uint8_t>(eax) == 0)
        EXIT_TO(DeltaBlock::SecondTextureFromFirstTriangle);                               /* je 0x18c26ac3 */

    /* 0x18C260F7..0x18C26129: the texture slot bias [0x18ca11d4] = 0x22 * (the three shade bytes, low 8 bits) */
    eax = (int32_t)(S[0x94 / 4] & 0xFFu);                  /* mov eax,[esp+94]; and eax,0xff */
    ecx = (int32_t)(S[0x9C / 4] & 0xFFu);                  /* mov ecx,[esp+9c]; and ecx,0xff */
    edx = (int32_t)(S[0x90 / 4] & 0xFFu);                  /* mov edx,[esp+90]; and edx,0xff */
    eax |= ecx;                                            /* or eax,ecx */
    eax |= edx;                                            /* or eax,edx */
    ecx = Add32(eax, Shl32(eax, 2));                       /* lea ecx,[eax+eax*4] */
    eax = Add32(eax, Shl32(ecx, 1));                       /* lea eax,[eax+ecx*2] */
    eax = Shl32(eax, 1);                                   /* shl eax,1 */
    TextureSlotBias() = eax;                               /* mov [0x18ca11d4],eax */

    /* 0x18C2612E..0x18C26155: one triangle, with its three corners in the same slot: the single SelectFirst call */
    eax = (int32_t)S[0x58 / 4];                            /* mov eax,[esp+58] */
    if (edi != eax)
        goto countTile1C;                                    /* cmp edi,eax; jne 0x18c26157 */
    if (eax != (int32_t)S[0x2C / 4])
        goto countTile1C;                                    /* cmp eax,[esp+2c]; jne 0x18c26157 */
    ecx = SetLow8(ecx, landscape::TextureSelectByte(static_cast<uint32_t>(edi)));   /* mov cl,[edi+0x18c3398c] */
    if (static_cast<int8_t>(static_cast<uint8_t>(ecx)) < 0)
        goto countTile1C;                                    /* test cl,cl; jl 0x18c26157 */
    device = GfxDevice::Current();                         /* mov ecx,[0x18c664f4] */
    ecx = (int32_t)(uintptr_t)device;
    TextureBatch::SelectFirst(device, edi);                /* push edi; call 0x18c278c0 */
    EXIT_TO(DeltaBlock::FirstTriangleStore);                                   /* jmp 0x18c267a1 */

countTile1C:
    /* 0x18C26157..0x18C261A4: the counts of the 0x1C and of the 0x1D flags of the three corners (eax, edi, [esp+2c]) */
    ecx = (int32_t)S[0x2C / 4];                            /* mov ecx,[esp+2c] */
    edx = 0;                                               /* xor edx,edx */
    edx = (ecx == 0x1C) ? 1 : 0;                           /* cmp ecx,0x1c; sete dl */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (eax == 0x1C) ? 1 : 0;                           /* cmp eax,0x1c; sete cl */
    edx = Add32(edx, ecx);                                 /* add edx,ecx */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (edi == 0x1C) ? 1 : 0;                           /* cmp edi,0x1c; sete cl */
    edx = Add32(edx, ecx);                                 /* add edx,ecx */
    S[0x18 / 4] = (uint32_t)edx;                           /* mov [esp+18],edx */
    edx = (int32_t)S[0x2C / 4];                            /* mov edx,[esp+2c] */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (edx == 0x1D) ? 1 : 0;                           /* cmp edx,0x1d; sete cl */
    edx = 0;                                               /* xor edx,edx */
    edx = (eax == 0x1D) ? 1 : 0;                           /* cmp eax,0x1d; sete dl */
    ecx = Add32(ecx, edx);                                 /* add ecx,edx */
    edx = 0;                                               /* xor edx,edx */
    edx = (edi == 0x1D) ? 1 : 0;                           /* cmp edi,0x1d; sete dl */
    ecx = Add32(ecx, edx);                                 /* add ecx,edx */
    edx = (int32_t)S[0x18 / 4];                            /* mov edx,[esp+18] */
    edx = Add32(edx, ecx);                                 /* add edx,ecx */
    if (edx != 3)
        goto splitTile1C;                                    /* cmp edx,3; jne 0x18c261b8 */

    /* 0x18C261A6..0x18C261B3: three corners of the 0x1C/0x1D kinds: the SelectFirst call with index 0x1D */
    device = GfxDevice::Current();                         /* mov ecx,[0x18c664f4] */
    ecx = (int32_t)(uintptr_t)device;
    TextureBatch::SelectFirst(device, 0x1D);               /* push 0x1d; call 0x18c278c0 */
    EXIT_TO(DeltaBlock::FirstTriangleStore);                                   /* jmp 0x18c267a1 */

splitTile1C:
    /* 0x18C261B8..0x18C261F2: the 0x1C tiles of the row and the column are replaced by 0x1D where the counts allow */
    edx = (int32_t)S[0x18 / 4];                            /* mov edx,[esp+18] */
    if (edx <= 0)
        goto loadThirdTile;                                    /* test edx,edx; jle 0x18c261f4 */
    if (ecx <= 0)
        goto loadThirdTile;                                    /* test ecx,ecx; jle 0x18c261f4 */
    if (edi != 0x1C)
        goto splitSecondTile;                                    /* cmp edi,0x1c; jne 0x18c261d2 */
    edi = 0x1D;                                            /* mov edi,0x1d */
    S[0x30 / 4] = (uint32_t)edi;                           /* mov [esp+30],edi */

splitSecondTile:
    if (eax != 0x1C)
        goto splitThirdTile;                                    /* cmp eax,0x1c; jne 0x18c261e0 */
    eax = 0x1D;                                            /* mov eax,0x1d */
    S[0x58 / 4] = (uint32_t)eax;                           /* mov [esp+58],eax */

splitThirdTile:
    ecx = (int32_t)S[0x2C / 4];                            /* mov ecx,[esp+2c] */
    if (ecx != 0x1C)
        goto matchFirstSecond;                                    /* cmp ecx,0x1c; jne 0x18c261f8 */
    ecx = 0x1D;                                            /* mov ecx,0x1d */
    S[0x2C / 4] = (uint32_t)ecx;                           /* mov [esp+2c],ecx */
    goto matchFirstSecond;                                        /* jmp 0x18c261f8 */

loadThirdTile:
    ecx = (int32_t)S[0x2C / 4];                            /* mov ecx,[esp+2c] */

matchFirstSecond:
    if (eax != ecx)
        goto matchSecondThird;                                    /* cmp eax,ecx; jne 0x18c26263 */

    /* 0x18C261FC..0x18C2623E: the first and second corner kinds are the same: the entry of their pair (eax = kind) */
    ecx = (int32_t)landscape::TextureKindByte(static_cast<uint32_t>(eax));   /* xor ecx; mov cl,[eax+0x18c33868] */
    eax = ecx;                                             /* mov eax,ecx */
    ecx = 0;                                               /* xor ecx,ecx */
    edx = Sub32(Shl32(Add32(eax, Shl32(eax, 2)), 3), eax);   /* lea edx,[eax+eax*4]; shl edx,3; sub edx,eax (39 * eax) */
    eax = 0;                                               /* xor eax,eax */
    eax = (int32_t)landscape::TextureKindByte(static_cast<uint32_t>(edi));   /* mov al,[edi+0x18c33868] */
    edx = Add32(edx, eax);                                 /* add edx,eax */
    ecx = (int32_t)Byte((GFX_ADDR(S4R_landscapeColours) + 0x83) + static_cast<uint32_t>(edx) * 4u);   /* mov cl,[edx*4+0x18c76c1b] */
    eax = (int32_t)((GFX_ADDR(S4R_landscapeColours) + 0x80) + static_cast<uint32_t>(edx) * 4u);       /* lea eax,[edx*4+0x18c76c18] */
    edx = ebp & 0xFF;                                      /* mov edx,ebp; and edx,0xff */
    ecx &= edx;                                            /* and ecx,edx */
    edx = (int32_t)Byte(static_cast<uint32_t>(eax));       /* xor edx,edx; mov dl,[eax] */
    edi = Add32(ecx, Shl32(edx, 2));                       /* lea edi,[ecx+edx*4] */
    ecx = (int32_t)Byte(static_cast<uint32_t>(eax) + 1u);  /* xor ecx,ecx; mov cl,[eax+1] */
    edi = Add32(edi, ecx);                                 /* add edi,ecx */
    ecx = Shl32(Add32(edi, Shl32(edi, 3)), 4);             /* lea ecx,[edi+edi*8]; shl ecx,4 */
    ecx = Add32(ecx, GFX_ADDR(S4R_vertexTemplates));                          /* add ecx,0x18ca08c8 */
    goto textureChosen;

matchSecondThird:
    /* 0x18C26263..0x18C262B7: the first corner kind equals the index edi: the entry of the other pair */
    if (eax != edi)
        goto matchThirdFirst;                                    /* cmp eax,edi; jne 0x18c262b9 */
    edx = 0;                                               /* xor edx,edx */
    edx = (int32_t)landscape::TextureKindByte(static_cast<uint32_t>(eax));   /* mov dl,[eax+0x18c33868] */
    eax = edx;                                             /* mov eax,edx */
    edx = Sub32(Shl32(Add32(eax, Shl32(eax, 2)), 3), eax);   /* lea edx,[eax+eax*4]; shl edx,3; sub edx,eax (39 * eax) */
    eax = 0;                                               /* xor eax,eax */
    eax = (int32_t)landscape::TextureKindByte(static_cast<uint32_t>(ecx));   /* mov al,[ecx+0x18c33868] */
    ecx = 0;                                               /* xor ecx,ecx */
    edx = Add32(edx, eax);                                 /* add edx,eax */
    ecx = (int32_t)Byte((GFX_ADDR(S4R_landscapeColours) + 0x83) + static_cast<uint32_t>(edx) * 4u);   /* mov cl,[edx*4+0x18c76c1b] */
    eax = (int32_t)((GFX_ADDR(S4R_landscapeColours) + 0x80) + static_cast<uint32_t>(edx) * 4u);       /* lea eax,[edx*4+0x18c76c18] */
    edx = ebp & 0xFF;                                      /* mov edx,ebp; and edx,0xff */
    ecx &= edx;                                            /* and ecx,edx */
    edx = (int32_t)Byte(static_cast<uint32_t>(eax));       /* xor edx,edx; mov dl,[eax] */
    edi = Add32(ecx, Shl32(edx, 2));                       /* lea edi,[ecx+edx*4] */
    ecx = (int32_t)Byte(static_cast<uint32_t>(eax) + 1u);  /* xor ecx,ecx; mov cl,[eax+1] */
    edi = Add32(edi, ecx);                                 /* add edi,ecx */
    ecx = Shl32(Add32(edi, Shl32(edi, 3)), 4);             /* lea ecx,[edi+edi*8]; shl ecx,4 */
    ecx = Add32(ecx, (GFX_ADDR(S4R_vertexTemplates) + 0x30));                          /* add ecx,0x18ca08f8 */
    goto textureChosen;

matchThirdFirst:
    /* 0x18C262B9..0x18C26307: the index edi equals the second corner kind: the entry of the third pair */
    if (edi != ecx)
        goto resolveTriple;                                    /* cmp edi,ecx; jne 0x18c2630c */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (int32_t)landscape::TextureKindByte(static_cast<uint32_t>(edi));   /* mov cl,[edi+0x18c33868] */
    edx = Sub32(Shl32(Add32(ecx, Shl32(ecx, 2)), 3), ecx);   /* lea edx,[ecx+ecx*4]; shl edx,3; sub edx,ecx (39 * ecx) */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (int32_t)landscape::TextureKindByte(static_cast<uint32_t>(eax));   /* mov cl,[eax+0x18c33868] */
    edx = Add32(edx, ecx);                                 /* add edx,ecx */
    ecx = ebp & 0xFF;                                      /* mov ecx,ebp; and ecx,0xff */
    eax = (int32_t)((GFX_ADDR(S4R_landscapeColours) + 0x80) + static_cast<uint32_t>(edx) * 4u);       /* lea eax,[edx*4+0x18c76c18] */
    edx = 0;                                               /* xor edx,edx */
    edx = (int32_t)Byte(static_cast<uint32_t>(eax) + 3u);  /* mov dl,[eax+3] */
    edx &= ecx;                                            /* and edx,ecx */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (int32_t)Byte(static_cast<uint32_t>(eax));       /* mov cl,[eax] */
    edi = Add32(edx, Shl32(ecx, 2));                       /* lea edi,[edx+ecx*4] */
    edx = 0;                                               /* xor edx,edx */
    edx = (int32_t)Byte(static_cast<uint32_t>(eax) + 1u);  /* mov dl,[eax+1] */
    edi = Add32(edi, edx);                                 /* add edi,edx */
    ecx = Shl32(Add32(edi, Shl32(edi, 3)), 4);             /* lea ecx,[edi+edi*8]; shl ecx,4 */
    ecx = Add32(ecx, (GFX_ADDR(S4R_vertexTemplates) + 0x60));                          /* add ecx,0x18ca0928 */
    goto textureChosen;

resolveTriple:
    /* 0x18C2630C..0x18C26331: the six pushes of TileTriple::Resolve (see the file comment for the arguments) */
    ret = TileTriple::Resolve(reinterpret_cast<int32_t *>(&S[0x30 / 4]),   /* p1 = [esp+30] */
                              reinterpret_cast<int32_t *>(&S[0x58 / 4]),   /* p2 = [esp+58] */
                              reinterpret_cast<int32_t *>(&S[0x2C / 4]),   /* p3 = [esp+2c] */
                              &landscape::TextureFlagByte(),              /* p4 = the flag byte */
                              0u,                                          /* sel */
                              &S[0x1C / 4]);                               /* out = [esp+1c] */
    eax = (int32_t)ret;                                    /* the callee's eax at its ret */
    eax = SetLow8(eax, landscape::TextureFlagByte());     /* mov al,[0x18ca11f0] */
    if (static_cast<uint8_t>(eax) != 0)
        EXIT_TO(DeltaBlock::FirstTriangleReload);                               /* test al,al; jne 0x18c264ca (after add esp,0x18) */
    ecx = (int32_t)S[0x58 / 4];                            /* mov ecx,[esp+58] */
    edi = (int32_t)S[0x2C / 4];                            /* mov edi,[esp+2c] */
    if (ecx != edi)
        EXIT_TO(DeltaBlock::FirstTriangleCheckTile);                               /* cmp ecx,edi; jne 0x18c26420 */

    /* 0x18C2634C..0x18C263A3: the last entry of the pair (ecx = kind, [esp+30]); the address goes to [esp+1c] */
    eax = 0;                                               /* xor eax,eax */
    edx = 0;                                               /* xor edx,edx */
    eax = (int32_t)landscape::TextureKindByte(static_cast<uint32_t>(ecx));   /* mov al,[ecx+0x18c33868] */
    ecx = Sub32(Shl32(Add32(eax, Shl32(eax, 2)), 3), eax);   /* lea ecx,[eax+eax*4]; shl ecx,3; sub ecx,eax (39 * eax) */
    eax = S[0x30 / 4];                                     /* mov eax,[esp+30] */
    edx = SetLow8(edx, landscape::TextureKindByte(static_cast<uint32_t>(eax)));   /* mov dl,[eax+0x18c33868] */
    ecx = Add32(ecx, edx);                                 /* add ecx,edx */
    edx = ebp & 0xFF;                                      /* mov edx,ebp; and edx,0xff */
    eax = (int32_t)((GFX_ADDR(S4R_landscapeColours) + 0x80) + static_cast<uint32_t>(ecx) * 4u);       /* lea eax,[ecx*4+0x18c76c18] */
    ecx = 0;                                               /* xor ecx,ecx */
    ecx = (int32_t)Byte(static_cast<uint32_t>(eax) + 3u);  /* mov cl,[eax+3] */
    ecx &= edx;                                            /* and ecx,edx */
    edx = 0;                                               /* xor edx,edx */
    edx = (int32_t)Byte(static_cast<uint32_t>(eax));       /* mov dl,[eax] */
    ecx = Add32(ecx, Shl32(edx, 2));                       /* lea ecx,[ecx+edx*4] */
    edx = 0;                                               /* xor edx,edx */
    edx = (int32_t)Byte(static_cast<uint32_t>(eax) + 1u);  /* mov dl,[eax+1] */
    ecx = Add32(ecx, edx);                                 /* add ecx,edx */
    ecx = Shl32(Add32(ecx, Shl32(ecx, 3)), 4);             /* lea ecx,[ecx+ecx*8]; shl ecx,4 */
    ecx = Add32(ecx, GFX_ADDR(S4R_vertexTemplates));                          /* add ecx,0x18ca08c8 */
firstTextureCursor:   /* also jumped to from EmitFirstTriangle (0x18C26472, 0x18C264C5) */
    esi = (int32_t)VertexEnd();                            /* mov esi,[0x18ca11d8] */
    S[0x1C / 4] = (uint32_t)ecx;                           /* mov [esp+1c],ecx */
    EXIT_TO(DeltaBlock::EmitFirstTriangle);                                   /* falls through into EmitFirstTriangle */

textureChosen:
    /* 0x18C2624C..0x18C26258: the record of the triangle (ecx) is stored in [esp+1c]; the flag [0x18ca11f0] picks the exit */
    edx = SetLow8(edx, landscape::TextureFlagByte());     /* mov dl,[0x18ca11f0] */
    S[0x1C / 4] = (uint32_t)ecx;                           /* mov [esp+1c],ecx */
    if (static_cast<uint8_t>(edx) == 0)
        EXIT_TO(DeltaBlock::EmitFirstTriangle);                               /* test dl,dl; je 0x18c263a4 */
    EXIT_TO(DeltaBlock::FirstTriangleSecondCopy);                                   /* jmp 0x18c264d4 */

#undef EXIT_TO
}

} // namespace engine::gfxengine::delta
