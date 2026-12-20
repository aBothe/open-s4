/*
 * GfxLandscapeTile27AE0.cpp - the landscape tile update of GfxEngine.dll (original 0x18C27AE0, batch 1 of 1).
 *
 * Convention (from the prologue and the ret of 0x18C27AE0): thiscall. ECX is the device object (the 0x76C-byte object at
 * 0x18C664F4, `mov edi,ecx`), and there is one stack argument, the table index (`mov eax,[esp+4]` on entry), which the
 * callee pops: `ret 4`. The original returns nothing useful in eax.
 * Rebuilt as: void S4R_GfxLandscapeTile27AE0(uint8_t *device, uint32_t index).
 *
 * Not hooked: the rebuild of this function is written, but it is not installed (the sibling 0x18C278C0 is another batch).
 *
 * The float work uses double for the intermediate sums (x87 keeps 64-bit mantissas; a float store rounds the result),
 * so a stored value equals the original's up to the rounding of a double sum of two floats (exact in practice).
 *
 * Owner: none of the classes of the rebuild (a function of GfxEngine's own globals); a free function in the engine namespace.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

namespace {

/* cdecl, five stack arguments, the caller cleans (add esp,0x14): 0x18C2E8CB (args esi, ebx, ebx+0x20, [0x18CA11E0], 8) */
typedef void(CC_CDECL *TileHelperFn)(uint32_t a, uint32_t b, uint32_t c, int32_t d, int32_t e);

/* stdcall, six stack arguments, the callee cleans (no add esp after the call): vtable slot 0x64 of the sub-object at
 * device+0x14; `this` is the first argument; returns eax (HRESULT) */
typedef uint32_t(CC_STDCALL *TileDeviceBltFn)(void *self, uint32_t a, uint32_t b, uint32_t c, int32_t d, uint32_t e);

/* stdcall, three stack arguments, the callee cleans: vtable slot 0x8C of the sub-object at device+0x14 */
typedef void(CC_STDCALL *TileDeviceFn3)(void *self, uint32_t a, uint32_t b);

/* thiscall, no stack arguments, returns eax: vtable slot 0x44 of the object at device+ebp*4+0x48 */
typedef uint32_t(CC_THISCALL *TileGetFn)(void *self);

inline void **VTableOf(void *obj) { return *(void ***)obj; }

inline float &FloatAt(uint32_t addr) { return GAME_VAR(float, addr); }

/* a float at addr += an int32 (the original's fild + fadd + fstp) */
inline void AddIntToFloat(uint32_t addr, int32_t d)
{
    float &f = FloatAt(addr);
    f = (float)((double)f + (double)d);
}

} // namespace

/*
 * 0x18C27AE0 (rebuilt): thiscall (device in the first argument here), one stack argument (index), ret 4.
 */
void S4R_GfxLandscapeTile27AE0(uint8_t *device, uint32_t index)
{
    /* 0x18C27AE7..0x18C27AF5: ebp = (int8)[index + 0x18C3398C] + [0x18CA11D4] */
    int32_t ebp = (int32_t)GAME_VAR(int8_t, 0x18C3398Cu + index) + GAME_VAR(int32_t, 0x18CA11D4);

    /* 0x18C27AFB: when ebp equals [0x18CA11CC] the body is skipped (je 0x18C27C4A, to the epilogue) */
    if (ebp != GAME_VAR(int32_t, 0x18CA11CC)) {
        /* 0x18C27B03: test byte [0x18C38FCC],1; jg 0x18C27B4B picks the Direct3D tile path (bit 0 set) */
        if ((GAME_VAR(uint8_t, 0x18C38FCC) & 1) == 0) {
            /* 0x18C27B0C..0x18C27B45: the software path, a loop of helper calls over the object range
             * [device+0 .. [0x18CA11D8]) with a stride of 0x60 bytes */
            uint32_t esi = *(uint32_t *)device;
            if (esi < GAME_VAR(uint32_t, 0x18CA11D8)) {          /* jae 0x18C27BFA (unsigned) */
                do {
                    uint32_t ebx = esi + 0x20;                    /* lea ebx,[esi+0x20] */
                    /* 0x18C27B1F..0x18C27B2E: helper(esi, ebx, ebx+0x20, [0x18CA11E0], 8), cdecl */
                    ((TileHelperFn)0x18C2E8CB)(esi, ebx, ebx + 0x20, GAME_VAR(int32_t, 0x18CA11E0), 8);
                    /* 0x18C27B33..0x18C27B43: esi += 0x60; loop while esi < [0x18CA11D8] (unsigned) */
                    esi += 0x60;
                } while (esi < GAME_VAR(uint32_t, 0x18CA11D8));
            }
            /* 0x18C27B46: jmp 0x18C27BFA */
        } else {
            /* 0x18C27B4B..0x18C27BC4: the Direct3D path. The span is [0x18CA11D8] - [device]; it must be a whole
             * number of 0x20-byte units above zero: test edx,0xFFFFFFE0; jle 0x18C27BFA */
            uint32_t start = *(uint32_t *)device;
            uint32_t end = GAME_VAR(uint32_t, 0x18CA11D8);
            int32_t span = (int32_t)(end - start);
            if ((int32_t)((uint32_t)span & 0xFFFFFFE0u) > 0) {
                /* 0x18C27B63..0x18C27B6D: when [0x18CA11FC] is non-zero and start < end, the loop moves the
                 * six float pairs of each 0x60-byte entry by the int constants at 0x18C38FF0 (x) and 0x18C38FF4 (y) */
                if (GAME_VAR(uint8_t, 0x18CA11FC) != 0) {
                    int32_t dx = GAME_VAR(int32_t, 0x18C38FF0);
                    int32_t dy = GAME_VAR(int32_t, 0x18C38FF4);
                    for (uint32_t base = start; base < end; base += 0x60) {
                        /* 0x18C27B71..0x18C27BB9: the loop body; the entry is at base */
                        AddIntToFloat(base + 0x00, dx);
                        AddIntToFloat(base + 0x04, dy);
                        AddIntToFloat(base + 0x20, dx);
                        AddIntToFloat(base + 0x24, dy);
                        AddIntToFloat(base + 0x40, dx);
                        AddIntToFloat(base + 0x44, dy);
                    }
                }

                /* 0x18C27BC6..0x18C27BCD: count = (end - start) >> 5 (sar, signed); the device vtable slot 0x64 */
                uint32_t sp = *(uint32_t *)device;                       /* edx = [device] (after the loop) */
                void *sub = *(void **)(device + 0x14);                   /* eax = [device+0x14] */
                int32_t count = (int32_t)(GAME_VAR(uint32_t, 0x18CA11D8) - sp) >> 5;
                /* 0x18C27BDE: stdcall(sub, 4, 0x1C4, sp, count, 0) through the vtable slot 0x64 */
                uint32_t hr = ((TileDeviceBltFn)VTableOf(sub)[0x64 / 4])(sub, 4, 0x1C4, sp, count, 0);
                /* 0x18C27BE1..0x18C27BF3: a non-zero result is reported; the flag 0x18C3A504 is cleared */
                if (hr != 0) {
                    ReportError(hr, reinterpret_cast<const char *>(uintptr_t(0x18C3A558)));
                    GAME_VAR(uint8_t, 0x18C3A504) = 0;
                }
            }
            /* 0x18C27BFA: falls through to the common tail below */
        }

        /* 0x18C27BFA..0x18C27C02: the saved index and the current pointer are reset */
        GAME_VAR(int32_t, 0x18CA11CC) = ebp;
        GAME_VAR(uint32_t, 0x18CA11D8) = *(uint32_t *)device;

        if ((GAME_VAR(uint8_t, 0x18C38FCC) & 1) == 0) {
            /* 0x18C27C10..0x18C27C27: the software tail: the table dword and the base for the next frame */
            int32_t ecx = GAME_VAR(int32_t, 0x18CA0804u + (uint32_t)ebp * 4);
            uint32_t eax = GAME_VAR(uint32_t, 0x18CA11EC);
            uint32_t ebpOut = ((uint32_t)ebp << 11) + eax;
            GAME_VAR(int32_t, 0x18CA11E0) = ecx;
            GAME_VAR(uint32_t, 0x18CA155C) = ebpOut;
        } else {
            /* 0x18C27C2F..0x18C27C44: the Direct3D tail. The object at device+ebp*4+0x48 is asked for a value through
             * the vtable slot 0x44 (thiscall, no arguments), then the sub-object's slot 0x8C is called with
             * (sub, 0, value) (stdcall) */
            void *obj = *(void **)(device + (uint32_t)ebp * 4 + 0x48);
            void *sub = *(void **)(device + 0x14);
            uint32_t value = ((TileGetFn)VTableOf(obj)[0x44 / 4])(obj);
            ((TileDeviceFn3)VTableOf(sub)[0x8C / 4])(sub, 0, value);
        }
    }

    /* 0x18C27C4A..0x18C27C5E: the float constants. V = [0x18C76788]; Q = V + [0x18C3396C] + [0x18C33970].
     * The stack argument slot (esp+4 after the pops) receives V here; later code reads and writes it again (argF). */
    float V = FloatAt(0x18C76788);
    float c1 = FloatAt(0x18C3396C);
    float c2 = FloatAt(0x18C33970);
    float T = FloatAt(0x18C76784);
    float K = FloatAt(0x18C3397C);
    float argF = V;
    double Q = ((double)V + (double)c1) + (double)c2;

    /* 0x18C27C69..0x18C27C74: fcom [0x18C3397C]; the greater branch is taken only when Q > K (C0 and C3 clear) */
    float R1;
    if (Q > (double)K) {
        /* 0x18C27C76: flag 0x18CA11F1 chooses between the two results */
        if (GAME_VAR(uint8_t, 0x18CA11F1) == 0) {
            /* 0x18C27C7F..0x18C27C94: R1 = [0x18C3A514] + K; the flag 0x18CA11F2 is set */
            R1 = (float)((double)FloatAt(0x18C3A514) + (double)K);
            GAME_VAR(uint8_t, 0x18CA11F2) = 1;
        } else {
            /* 0x18C27C96..0x18C27CA6: R1 = Q - K; the stack argument becomes argF - K */
            R1 = (float)(Q - (double)K);
            argF = (float)((double)argF - (double)K);
        }
    } else {
        /* 0x18C27C74 (jne taken): R1 = Q */
        R1 = (float)Q;
    }

    /* 0x18C27CAA..0x18C27CB2: [P0+0x18] = R1 and [P0+0x1C] = T, where P0 = [0x18CA11D8] */
    uint32_t p0 = GAME_VAR(uint32_t, 0x18CA11D8);
    FloatAt(p0 + 0x18) = R1;
    FloatAt(p0 + 0x1C) = T;

    /* 0x18C27CC1..0x18C27CD3: P1 = P0 + 0x20; [P1+0x18] = c1 + argF; [0x18CA11D8] = P1 */
    uint32_t p1 = p0 + 0x20;
    GAME_VAR(uint32_t, 0x18CA11D8) = p1;
    FloatAt(p1 + 0x18) = (float)((double)c1 + (double)argF);

    /* 0x18C27CDB..0x18C27CE7: [P1+0x1C] = T + c1 */
    FloatAt(p1 + 0x1C) = (float)((double)T + (double)c1);

    /* 0x18C27CF0..0x18C27D02: P2 = P1 + 0x20; [P2+0x18] = c2 + argF; [0x18CA11D8] = P2 */
    uint32_t p2 = p1 + 0x20;
    GAME_VAR(uint32_t, 0x18CA11D8) = p2;
    FloatAt(p2 + 0x18) = (float)((double)c2 + (double)argF);

    /* 0x18C27D0A..0x18C27D15: [P2+0x1C] = T */
    FloatAt(p2 + 0x1C) = T;

    /* 0x18C27D18: [0x18CA11D8] -= 0x40 (back to P0); 0x18C27D1F: ret 4 */
    GAME_VAR(uint32_t, 0x18CA11D8) = p2 - 0x40;
}

} // namespace engine::gfxengine
