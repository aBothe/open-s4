/*
 * GfxLandscapeTile278C0.cpp - the landscape tile update of GfxEngine.dll at 0x18C278C0..0x18C27ADD (not hooked yet).
 *
 * Convention (from the prologue and the ret): thiscall. ecx = the device object (the caller loads it from
 * GAME_VAR(0x18C664F4)); one stack argument, the table index at [esp+4] on entry (the caller pushes eax); the callee
 * pops it with `ret 4`. The function returns nothing: eax is not a result.
 *
 * Globals read or written (GfxEngine.dll addresses):
 *   0x18C3398C  int8 table indexed by the argument          0x18CA11D4  int32 offset added to that byte
 *   0x18CA11CC  int32, the last index (compared, then set)   0x18CA11D8  dword cursor: the end of the records
 *   0x18CA11E0  dword, the 2E8CB helper's 4th argument       0x18CA11EC  dword base of the tile array (index << 11)
 *   0x18CA155C  dword, the tile pointer of the non-D3D path  0x18CA0804  dword table indexed by the index
 *   0x18CA11FC  byte gate for the float pass                 0x18CA11F1  byte, 0x18CA11F2 byte (set to 1)
 *   0x18C38FCC  byte mode flags (bit 0: the surface path)    0x18C3A504  byte (cleared after an error)
 *   0x18C3A558  the "what" string of the error report        0x18C3A514  float E
 *   0x18C38FF0  int32 I0, 0x18C38FF4 int32 I4 (added to the float records)
 *   0x18C76788  float A, 0x18C76784  float D, 0x18C3396C float B, 0x18C3397C float C, 0x18C33970 float G
 * The float constants sit in .data beyond the raw data of the file (zero at load); they are read at run time.
 *
 * Helpers called (addresses in the original):
 *   0x18C2E8CB  cdecl, five stack arguments (caller pops 0x14)
 *   0x18C0FC80  cdecl ReportError(hr, what), in GfxEngineGlobals.hpp
 *   object at [this+0x14] (and the object at [this+0x48 + index*4]): vtable slot 0x44 (thiscall, no arguments, dword
 *   result), vtable slot 0x64 (stdcall, six arguments, callee pops), vtable slot 0x8C (stdcall, three arguments)
 *
 * Float arithmetic: the original keeps intermediate sums in x87 registers and stores them as float. The sums here are
 * single float additions, so the C float results match the stored values.
 *
 * Owner: none of the classes of the rebuild (a function of GfxEngine's own globals); a free function in the engine namespace.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

namespace {

/* cdecl, five stack arguments, the caller pops 0x14: 0x18C2E8CB (the record helper of the fill pass) */
typedef void(CC_CDECL *RecordHelperFn)(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e);

/* thiscall, no stack arguments, dword result: vtable slot 0x44 of the object in ecx */
typedef uint32_t(CC_THISCALL *ObjSlot44Fn)(void *self);

/* stdcall, six stack arguments, callee pops (no esp adjustment after the call): vtable slot 0x64 */
typedef uint32_t(CC_STDCALL *ObjSlot64Fn)(void *self, uint32_t a, uint32_t b, uint32_t c, int32_t d, uint32_t e);

/* stdcall, three stack arguments, callee pops: vtable slot 0x8C */
typedef void(CC_STDCALL *ObjSlot8CFn)(void *self, uint32_t zero, uint32_t value);

/* the vtable dword at +off of the object at addr (the object's first dword is its vtable pointer) */
inline uintptr_t VTableSlot(uintptr_t obj, uint32_t off)
{
    uintptr_t vtable = GAME_VAR(uintptr_t, obj);
    return GAME_VAR(uintptr_t, vtable + off);
}

/* the original's "fild dword; fadd dword [addr]; fstp dword [addr]": a float at addr gains an int32 */
inline void AddIntToFloat(uint32_t addr, int32_t v)
{
    GAME_VAR(float, addr) = GAME_VAR(float, addr) + (float)v;
}

} // namespace

/*
 * 0x18C278C0 (thiscall, one stack argument `index`, ret 4). `self` is the device object (ecx).
 */
void S4R_GfxLandscapeTile278C0(uint8_t *self, int32_t index)
{
    /* 0x18C278C0..0x18C278D5: ebp = (int8)[index + 0x18C3398C] + [0x18CA11D4] */
    int32_t ebp = (int32_t)GAME_VAR(int8_t, (uint32_t)(0x18C3398Cu + (uint32_t)index));
    ebp = (int32_t)((uint32_t)ebp + (uint32_t)GAME_VAR(int32_t, 0x18CA11D4));

    /* 0x18C278DB: je 0x18C27A2A when ebp == [0x18CA11CC]; the whole body below is skipped then */
    if (ebp != GAME_VAR(int32_t, 0x18CA11CC)) {
        /* 0x18C278E3..0x18C278EA: test byte [0x18C38FCC], 1; jg 0x18C2792B (bit 0 set) */
        if (GAME_VAR(uint8_t, 0x18C38FCC) & 1) {
            /* 0x18C2792B..0x18C2793D: span = [0x18CA11D8] - [this]; skip the float pass when (span & ~0x1F) <= 0 */
            uint32_t cursor = GAME_VAR(uint32_t, 0x18CA11D8);
            uint32_t m0 = GAME_VAR(uint32_t, self);
            uint32_t span = cursor - m0;
            if ((int32_t)(span & 0xFFFFFFE0u) > 0) {
                /* 0x18C27943..0x18C2799C: the float pass over the records from [this] (gate [0x18CA11FC], pre-check m0 < cursor) */
                if (GAME_VAR(uint8_t, 0x18CA11FC) != 0 && m0 < GAME_VAR(uint32_t, 0x18CA11D8)) {
                    uint32_t x = m0;
                    do {
                        /* 0x18C27951..0x18C2798A (eax = x + 0x60 in the original): six float += int32 at the record */
                        AddIntToFloat(x + 0x00u, GAME_VAR(int32_t, 0x18C38FF0)); /* [eax-0x60] += I0 */
                        AddIntToFloat(x + 0x04u, GAME_VAR(int32_t, 0x18C38FF4)); /* [eax-0x5C] += I4 */
                        AddIntToFloat(x + 0x20u, GAME_VAR(int32_t, 0x18C38FF0)); /* [eax-0x40] += I0 */
                        AddIntToFloat(x + 0x24u, GAME_VAR(int32_t, 0x18C38FF4)); /* [eax-0x3C] += I4 */
                        AddIntToFloat(x + 0x40u, GAME_VAR(int32_t, 0x18C38FF0)); /* [eax-0x20] += I0 */
                        AddIntToFloat(x + 0x44u, GAME_VAR(int32_t, 0x18C38FF4)); /* [eax-0x1C] += I4 */
                        /* 0x18C2799C..0x18C279A4: loop while the next record (eax) is below [0x18CA11D8] */
                        x += 0x60u;
                    } while (x < GAME_VAR(uint32_t, 0x18CA11D8));
                }

                /* 0x18C279A6..0x18C279D3: the record call through the object at [this+0x14] */
                uint32_t m0b = GAME_VAR(uint32_t, self);                       /* 0x18C279A6: mov edx,[edi] */
                uint32_t objPtr = GAME_VAR(uint32_t, self + 0x14);             /* 0x18C279A8: mov eax,[edi+0x14] */
                int32_t count = (int32_t)(GAME_VAR(uint32_t, 0x18CA11D8) - m0b) >> 5; /* 0x18C279AB..0x18C279B1: sar ecx,5 */
                ObjSlot64Fn slot64 = (ObjSlot64Fn)VTableSlot(objPtr, 0x64);     /* 0x18C279AF..0x18C279BE: call [esi+0x64] */
                uint32_t r = slot64((void *)objPtr, 4, 0x1C4, m0b, count, 0);
                if (r != 0) {
                    /* 0x18C279C5..0x18C279D3: ReportError(r, "what" at 0x18C3A558), then clear the byte */
                    ReportError(r, (const char *)(uintptr_t)0x18C3A558u);
                    GAME_VAR(uint8_t, 0x18C3A504) = 0;
                }
            }
        } else {
            /* 0x18C278EC..0x18C27926: the record pass: 0x18C2E8CB(x, x+0x20, x+0x40, [0x18CA11E0], 8) for each
             * 0x60-byte record from [this] while below [0x18CA11D8] */
            uint32_t x = GAME_VAR(uint32_t, self);                            /* 0x18C278EC: mov esi,[edi] */
            if (x < GAME_VAR(uint32_t, 0x18CA11D8)) {                         /* 0x18C278F5: jae 0x18C279DA */
                do {
                    /* 0x18C278FF..0x18C2790E */
                    ((RecordHelperFn)(uintptr_t)0x18C2E8CBu)(
                        x, x + 0x20u, x + 0x40u, GAME_VAR(uint32_t, 0x18CA11E0), 8u);
                    /* 0x18C27913..0x18C27923 */
                    x += 0x60u;
                } while (x < GAME_VAR(uint32_t, 0x18CA11D8));
            }
        }

        /* 0x18C279DA..0x18C279E9: [0x18CA11D8] = [this]; [0x18CA11CC] = ebp */
        uint8_t flags = GAME_VAR(uint8_t, 0x18C38FCC);
        GAME_VAR(uint32_t, 0x18CA11D8) = GAME_VAR(uint32_t, self);
        GAME_VAR(int32_t, 0x18CA11CC) = ebp;

        if (flags & 1) {
            /* 0x18C2799F..0x18C27A1A: 0x18C27A0F: the object at [this + index*4 + 0x48] */
            uint32_t objA = GAME_VAR(uint32_t, (uintptr_t)self + 0x48u + (uint32_t)ebp * 4u); /* mov ecx,[edi+ebp*4+0x48] */
            uint32_t objB = GAME_VAR(uint32_t, self + 0x14);                    /* mov edx,[edi+0x14] */
            uintptr_t vtableB = GAME_VAR(uintptr_t, objB);                      /* mov esi,[edx] (read before the call) */
            ObjSlot44Fn slot44 = (ObjSlot44Fn)VTableSlot(objA, 0x44);            /* mov eax,[ecx]; call [eax+0x44] */
            uint32_t r44 = slot44((void *)objA);
            uint32_t objC = GAME_VAR(uint32_t, self + 0x14);                    /* 0x18C27A1D: mov ecx,[edi+0x14] */
            /* 0x18C27A20..0x18C27A24: push eax; push 0; push ecx; call [esi+0x8C] */
            ObjSlot8CFn slot8C = (ObjSlot8CFn)GAME_VAR(uintptr_t, vtableB + 0x8C);
            slot8C((void *)objC, 0, r44);
        } else {
            /* 0x18C279F1..0x18C27A0D: [0x18CA11E0] = table[ebp]; [0x18CA155C] = (ebp << 11) + [0x18CA11EC] */
            GAME_VAR(uint32_t, 0x18CA11E0) = GAME_VAR(uint32_t, 0x18CA0804u + (uint32_t)ebp * 4u);
            uint32_t base = GAME_VAR(uint32_t, 0x18CA11ECu);
            GAME_VAR(uint32_t, 0x18CA155Cu) = ((uint32_t)ebp << 11) + base;
        }
    }

    /* 0x18C27A2A..0x18C27A30: ecx = [0x18CA11D8], the cursor; every path reaches here with ecx equal to it */
    uint32_t P = GAME_VAR(uint32_t, 0x18CA11D8);

    /* 0x18C27A30..0x18C27A4C: st1 = A + B, st0 = B; compare B with C */
    float A = GAME_VAR(float, 0x18C76788);
    float B = GAME_VAR(float, 0x18C3396C);
    float S = A + B;
    float C = GAME_VAR(float, 0x18C3397C);
    if (!(B > C)) {
        /* 0x18C27A71: jne taken on <= (or unordered): [P+0x18] = B */
        GAME_VAR(float, P + 0x18u) = B;
    } else if (GAME_VAR(uint8_t, 0x18CA11F1) == 0) {
        /* 0x18C27A55: je 0x18C27A71: [P+0x18] = B */
        GAME_VAR(float, P + 0x18u) = B;
    } else {
        /* 0x18C27A57..0x18C27A68: [P+0x18] = E + C; [0x18CA11F2] = 1 */
        float E = GAME_VAR(float, 0x18C3A514);
        GAME_VAR(float, P + 0x18u) = E + C;
        GAME_VAR(uint8_t, 0x18CA11F2) = 1;
    }

    /* 0x18C27A74..0x18C27A86: [P+0x1C] = D + B */
    float D = GAME_VAR(float, 0x18C76784);
    float DB = D + B;
    GAME_VAR(float, P + 0x1Cu) = DB;

    /* 0x18C27A89..0x18C27A96: cursor += 0x20; [cursor+0x18] = S (fst, the value stays on the stack) */
    GAME_VAR(uint32_t, 0x18CA11D8) = P + 0x20u;
    GAME_VAR(float, P + 0x38u) = S;

    /* 0x18C27A99..0x18C27AAA: [cursor+0x1C] = D + B again (cursor is P + 0x20) */
    GAME_VAR(float, P + 0x3Cu) = DB;

    /* 0x18C27AAD..0x18C27ABD: st0 = G; st1 = S + G (never stored: popped at 0x18C27ACB); cursor += 0x20 */
    float G = GAME_VAR(float, 0x18C33970);
    (void)(S + G);
    GAME_VAR(uint32_t, 0x18CA11D8) = P + 0x40u;

    /* 0x18C27AC2: [cursor+0x18] = G (cursor is P + 0x40) */
    GAME_VAR(float, P + 0x58u) = G;

    /* 0x18C27AC5..0x18C27AD3: ecx = cursor (P + 0x40); [ecx+0x1C] = D */
    GAME_VAR(float, P + 0x5Cu) = D;

    /* 0x18C27AD6: cursor -= 0x40 (back to P) */
    GAME_VAR(uint32_t, 0x18CA11D8) = GAME_VAR(uint32_t, 0x18CA11D8) - 0x40u;

    /* 0x18C27ADD: ret 4 */
}

} /* namespace engine::gfxengine */
