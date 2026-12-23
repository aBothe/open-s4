/*
 * RebuiltGfxEngine_Setters.cpp - setters, getters and small exports of GfxEngine.dll as methods of RebuiltGfxEngine
 * (declarations in RebuiltGfxEngine.hpp, to be added by the integrator). Every function is tagged with its address.
 * Conventions: the exports are stdcall with this first and the ret N of the original; the helpers called by address are
 * typed at their call sites with the convention of their own prologue and ret.
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

namespace {

/* the value byte and the index dword of one SetIndexWave slot (0x18C66544.. and 0x18C66558.., one pair per slot) */
inline void StoreIndexWaveSlot(uint8_t &value, uint32_t &index, uint32_t newIndex, uint8_t newValue)
{
    value = newValue;
    index = newIndex;
}

/* 0x18C3A038: the object info block of SetGfxObject (0xB8 dwords, 0x2E0 bytes) */
constexpr uint32_t kGfxObjectInfoDwords = 0xB8;

/* 0x18C0F4E0, no arguments (plain ret): 1 when the device at 0x18C664F4 exists and its byte at +0x6F5 is set, else 0 */
inline bool DeviceByte6F5Set()
{ return ((bool(CC_CDECL *)())0x18C0F4E0)(); }
/* 0x18C0F500, no arguments (plain ret): the same check for the byte at +0x6F4 */
inline bool DeviceByte6F4Set()
{ return ((bool(CC_CDECL *)())0x18C0F500)(); }

/* 0x18C02050, cdecl (two stack arguments, the caller cleans; plain ret): stores the map size and the cell array
 * pointer into the engine's tables 0x18C3B6B4, 0x18C3B6BC and 0x18C3B398 (the size squared) */
inline void StoreLayerTables(int32_t mapSize, void *cells)
{ ((void(CC_CDECL *)(int32_t, void *))0x18C02050)(mapSize, cells); }

/* 0x18C2C1F0, cdecl (two stack arguments, the caller cleans; plain ret). The caller pushes mapSize first and the
 * landscape second, so the callee reads them as (landscape, mapSize). The body is not rebuilt. */
inline void SetupLayerTables(void *landscape, int32_t mapSize)
{ ((void(CC_CDECL *)(void *, int32_t))0x18C2C1F0)(landscape, mapSize); }

/* 0x18C11990, cdecl, no arguments (plain ret): reads the map size 0x18C39008 as a float. The body is not rebuilt. */
inline void LayerScaleStep()
{ ((void(CC_CDECL *)())0x18C11990)(); }

/* 0x18C11A40, cdecl, no arguments: clears 0x19A1 dwords at 0x18C66AC8 and counts the cells of the layer. The body is
 * not rebuilt. */
inline void ClearAndCountLayer()
{ ((void(CC_CDECL *)())0x18C11A40)(); }

/* MSVCRT _controlfp through the import slot 0x18C31078, cdecl (the caller cleans; the result is the old control word) */
inline unsigned ControlFp(unsigned value, unsigned mask)
{ return ((unsigned(CC_CDECL *)(unsigned, unsigned))IAT_PTR(0x18C31078))(value, mask); }

} /* namespace */

/* 0x18C06E60: SetIndexWave2 (stdcall, this + 2 arguments, ret 0xC). Stores the value byte at 0x18C66545 and the
 * index dword at 0x18C6655C. */
void RebuiltGfxEngine::SetIndexWave2(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66545), GAME_VAR(uint32_t, 0x18C6655C), index, value); }

/* 0x18C06E80: SetIndexWave3 (stdcall, ret 0xC). Value 0x18C66546, index 0x18C66560. */
void RebuiltGfxEngine::SetIndexWave3(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66546), GAME_VAR(uint32_t, 0x18C66560), index, value); }

/* 0x18C06EA0: SetIndexWave4 (stdcall, ret 0xC). Value 0x18C66547, index 0x18C66564. */
void RebuiltGfxEngine::SetIndexWave4(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66547), GAME_VAR(uint32_t, 0x18C66564), index, value); }

/* 0x18C06EC0: SetIndexWave5 (stdcall, ret 0xC). Value 0x18C66548, index 0x18C66568. */
void RebuiltGfxEngine::SetIndexWave5(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66548), GAME_VAR(uint32_t, 0x18C66568), index, value); }

/* 0x18C06EE0: SetIndexWave6 (stdcall, ret 0xC). Value 0x18C66549, index 0x18C6656C. */
void RebuiltGfxEngine::SetIndexWave6(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66549), GAME_VAR(uint32_t, 0x18C6656C), index, value); }

/* 0x18C06F00: SetIndexWave7 (stdcall, ret 0xC). Value 0x18C6654A, index 0x18C66570. */
void RebuiltGfxEngine::SetIndexWave7(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C6654A), GAME_VAR(uint32_t, 0x18C66570), index, value); }

/* 0x18C06F20: SetIndexWave8 (stdcall, ret 0xC). Value 0x18C6654B, index 0x18C66574. */
void RebuiltGfxEngine::SetIndexWave8(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C6654B), GAME_VAR(uint32_t, 0x18C66574), index, value); }

/* 0x18C06F40: SetIndexWave9 (stdcall, ret 0xC). Value 0x18C6654C, index 0x18C66578. */
void RebuiltGfxEngine::SetIndexWave9(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C6654C), GAME_VAR(uint32_t, 0x18C66578), index, value); }

/* 0x18C06F60: SetIndexWave10 (stdcall, ret 0xC). Value 0x18C6654D, index 0x18C6657C. */
void RebuiltGfxEngine::SetIndexWave10(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C6654D), GAME_VAR(uint32_t, 0x18C6657C), index, value); }

/* 0x18C06F80: SetIndexWave11 (stdcall, ret 0xC). Value 0x18C6654E, index 0x18C66580. */
void RebuiltGfxEngine::SetIndexWave11(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C6654E), GAME_VAR(uint32_t, 0x18C66580), index, value); }

/* 0x18C06FA0: SetIndexWave12 (stdcall, ret 0xC). Value 0x18C6654F, index 0x18C66584. */
void RebuiltGfxEngine::SetIndexWave12(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C6654F), GAME_VAR(uint32_t, 0x18C66584), index, value); }

/* 0x18C06FC0: SetIndexWave13 (stdcall, ret 0xC). Value 0x18C66550, index 0x18C66588. */
void RebuiltGfxEngine::SetIndexWave13(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66550), GAME_VAR(uint32_t, 0x18C66588), index, value); }

/* 0x18C06FE0: SetIndexWave14 (stdcall, ret 0xC). Value 0x18C66551, index 0x18C6658C. */
void RebuiltGfxEngine::SetIndexWave14(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66551), GAME_VAR(uint32_t, 0x18C6658C), index, value); }

/* 0x18C07000: SetIndexWave15 (stdcall, ret 0xC). Value 0x18C66552, index 0x18C66590. */
void RebuiltGfxEngine::SetIndexWave15(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66552), GAME_VAR(uint32_t, 0x18C66590), index, value); }

/* 0x18C07020: SetIndexWave16 (stdcall, ret 0xC). Value 0x18C66553, index 0x18C66594. */
void RebuiltGfxEngine::SetIndexWave16(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66553), GAME_VAR(uint32_t, 0x18C66594), index, value); }

/* 0x18C07040: SetIndexWave17 (stdcall, ret 0xC). Value 0x18C66554, index 0x18C66598. */
void RebuiltGfxEngine::SetIndexWave17(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66554), GAME_VAR(uint32_t, 0x18C66598), index, value); }

/* 0x18C07060: SetIndexWave18 (stdcall, ret 0xC). Value 0x18C66555, index 0x18C6659C. */
void RebuiltGfxEngine::SetIndexWave18(uint32_t index, uint8_t value)
{ StoreIndexWaveSlot(GAME_VAR(uint8_t, 0x18C66555), GAME_VAR(uint32_t, 0x18C6659C), index, value); }

/* 0x18C07CC0: SetFoggingRange (stdcall, this + 2 arguments, ret 0xC). The range lo..hi goes to 0x18C38700 and
 * 0x18C38704. A negative hi resets the stored pair to 0x7D0 and -1 and leaves the fading range alone; otherwise the
 * fading range widens: 0x18C39080 takes the smaller of itself and lo, 0x18C39084 the larger of itself and hi (signed
 * compares). */
void RebuiltGfxEngine::SetFoggingRange(int32_t lo, int32_t hi)
{
    GAME_VAR(int32_t, 0x18C38700) = lo;
    GAME_VAR(int32_t, 0x18C38704) = hi;
    if (hi < 0) {
        GAME_VAR(int32_t, 0x18C38700) = 0x7D0;
        GAME_VAR(int32_t, 0x18C38704) = -1;
        return;
    }
    if (lo < GAME_VAR(int32_t, 0x18C39080))
        GAME_VAR(int32_t, 0x18C39080) = lo;
    if (hi > GAME_VAR(int32_t, 0x18C39084))
        GAME_VAR(int32_t, 0x18C39084) = hi;
}

/* 0x18C076E0: SetGfxObject (stdcall, this + 1 argument, ret 8). A NULL argument stores 0xFFFF0001 in the first dword
 * of the object block at 0x18C3A038; otherwise the 0xB8 dwords of the argument are copied there (rep movsd). */
void RebuiltGfxEngine::SetGfxObject(const uint32_t *info)
{
    if (info == nullptr) {
        GAME_VAR(uint32_t, 0x18C3A038) = 0xFFFF0001;
        return;
    }
    uint32_t *dst = &GAME_VAR(uint32_t, 0x18C3A038);
    for (uint32_t i = 0; i < kGfxObjectInfoDwords; ++i)
        dst[i] = info[i];
}

/* 0x18C22F20: SetEffectSystemInterfacePtr (stdcall, this + 1 argument, ret 8). Stores the pointer at 0x18C7676C. */
void RebuiltGfxEngine::SetEffectSystemInterfacePtr(void *ptr)
{
    GAME_VAR(void *, 0x18C7676C) = ptr;
}

/* 0x18C07B90: Use4444Palettes (stdcall, this only, ret 4). The original computes (landscape bit 0 of 0x18C38FCC clear
 * ? 1 : 0) - 1 with a dec on the whole register, then ANDs the low byte with the flag at 0x18C3907A: the result is that
 * flag when bit 0 of 0x18C38FCC is set, and 0 otherwise. The result is a byte, as the original returns it in al. */
uint8_t RebuiltGfxEngine::Use4444Palettes()
{
    if (GAME_VAR(uint8_t, 0x18C38FCC) & 1)
        return GAME_VAR(uint8_t, 0x18C3907A);
    return 0;
}

/* 0x18C05DD0: IsInitialized (stdcall, this only, ret 4). Returns the result of 0x18C0F4E0 when bit 0 of 0x18C38FCC is
 * set, else of 0x18C0F500 (both plain calls; their eax is returned unchanged). */
bool RebuiltGfxEngine::IsInitialized()
{
    if (GAME_VAR(uint8_t, 0x18C38FCC) & 1)
        return DeviceByte6F5Set();
    return DeviceByte6F4Set();
}

/* 0x18C07710: GetCurrentZoomFactor (stdcall, this only, ret 4). Returns the float at 0x18C39060 (on the x87 stack, as
 * the MSVC float return). */
float RebuiltGfxEngine::GetCurrentZoomFactor()
{
    return GAME_VAR(float, 0x18C39060);
}

/* 0x18C05210: GetGfxInterfaceVersion (no arguments, plain ret: mov eax, 0xE5). The export name is a macro of
 * IGfxEngine.hpp, so the member is named InterfaceVersion; the value is GFX_INTERFACE_VERSION. */
unsigned RebuiltGfxEngine::InterfaceVersion()
{
    return GFX_INTERFACE_VERSION;
}

/* 0x18C07500: BeginWriteToVideoSurface (stdcall, this + the pitch pointer, ret 8). Without the render setup flag (+0x14)
 * the result is NULL. Otherwise the surface helper 0x18C082F0 (stdcall, ret 0xC) is called with (this, 0, pitch) and its
 * result is returned. */
uint16_t *RebuiltGfxEngine::BeginWriteToVideoSurface(unsigned *pitch)
{
    if (renderSetupFlag == 0)
        return nullptr;
    return ((uint16_t *(CC_STDCALL *)(IGfxEngine *, uint32_t, unsigned *))0x18C082F0)(this, 0, pitch);
}

/* 0x18C07520: EndWriteToVideoSurface (stdcall, this only, ret 4). Without the render setup flag (+0x14) the result is
 * false. Otherwise the helper 0x18C083F0 (stdcall, ret 8) is called with (this, 0) and its result is compared with 0. */
bool RebuiltGfxEngine::EndWriteToVideoSurface()
{
    if (renderSetupFlag == 0)
        return false;
    return ((bool(CC_STDCALL *)(IGfxEngine *, uint32_t))0x18C083F0)(this, 0);
}

/* 0x18C05090: SetObjectLayerAccess (stdcall, this + 3 arguments, ret 0x10). The object info procedure goes to
 * 0x18C7675C, the object array to 0x18C39054 and the second array to 0x18C39058. */
void RebuiltGfxEngine::SetObjectLayerAccess(GfxObjectInfoProc proc, uint16_t *objects, uint16_t *layer2)
{
    GAME_VAR(GfxObjectInfoProc, 0x18C7675C) = proc;
    GAME_VAR(uint16_t *, 0x18C39054) = objects;
    GAME_VAR(uint16_t *, 0x18C39058) = layer2;
}

/* 0x18C05020: SetGfxLayerAccess (stdcall, this + 2 arguments, ret 0xC). Stores the map size (0x18C39008), the cell array
 * (0x18C3900C, as its address), the flag at 0x18C3906A and the full-redraw flag at 0x18C3906B (both 1). Then the
 * original calls 0x18C02050 with (mapSize, cells), sets the control word to 0x300 with _controlfp (keeping the old
 * one), calls 0x18C2C1F0 (landscape, mapSize), 0x18C11990 and 0x18C11A40, and restores the control word. */
void RebuiltGfxEngine::SetGfxLayerAccess(int32_t mapSize, void *landscape)
{
    LayerMapSize() = mapSize;
    LayerCells() = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(landscape));
    GAME_VAR(uint8_t, 0x18C3906A) = 1;
    LayerFullRedraw() = 1;
    StoreLayerTables(mapSize, landscape);
    const unsigned oldControlWord = ControlFp(0x300, 0x300);
    SetupLayerTables(landscape, mapSize);
    LayerScaleStep();
    ClearAndCountLayer();
    ControlFp(oldControlWord, 0x300);
}

} /* namespace engine::gfxengine */
