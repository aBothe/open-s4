/*
 * HardwareProbe.cpp - GfxEngine.dll 0x18C01000 (the probe of IsHardwareRenderingAvailable) and 0x18C01F20 (its texture
 * format callback). The probe creates an IDirectDraw7 device with Direct3D, a primary and a test surface, checks the
 * caps and the texture formats and releases what it made. The error codes, the trace texts and the order of the calls
 * are the original's. COM calls are stdcall with the object pushed.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "engine/WinApi.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"
#include "engine/gfxengine/HardwareProbe.hpp"
#include "engine/gfxengine/opengl/DirectDrawBackend.hpp"

namespace engine::gfxengine {

namespace {

/* DirectDraw, Direct3D and capability constants */
constexpr uint32_t kCoopExclusive = 0x11;           /* DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE */
constexpr uint32_t kCoopNormal = 0x08;              /* DDSCL_NORMAL */
constexpr uint32_t kHostIdentifier = 1;             /* DDGDI_GETHOSTIDENTIFIER */
constexpr uint32_t kCapsBlt = 0x40;                 /* DDCAPS_BLT */
constexpr uint32_t kCapsColorKey = 0x400000;        /* DDCAPS_COLORKEY */
constexpr uint32_t kCapsBltColorFill = 0x04000000;  /* DDCAPS_BLTCOLORFILL */
constexpr uint32_t kDeviceTextureCaps = 0x200 | 0x400; /* D3DDEVCAPS bits both required */
constexpr uint32_t kRenderDepth16 = 0x400;          /* DDBD_16 */
constexpr uint32_t kNeededDestBlend = 4;            /* D3DPBLENDCAPS bit of the destination blend */
constexpr uint32_t kMinVideoMemory = 8000000;
constexpr uint32_t kChipsetPermedia2 = 0x3D07;
constexpr uint32_t kChipsetSavage[] = {0x8A22, 0x8A13, 0x9102};

/* the error codes (0 = hardware rendering is possible) */
enum ProbeError : uint32_t {
    kOk = 0,
    kNoDirectDraw = 1,
    kNoCreateEx = 2,
    kCreateFailed = 3,
    kQueryDirectDraw = 4,
    kCooperativeLevel = 5,
    kQueryDirect3D = 6,
    kPrimaryOrTestSurface = 7, /* also: no memory for the primary wrapper */
    kPrimarySurface = 8,
    kPixelFormat = 9,
    kNoTestWrapper = 0xA,
    kCapsOrSize = 0xB,
    kBitDepth = 0xC,
    kVideoMemory = 0xD,
    kBlitCaps = 0xE,
    kColorKeyCaps = 0xF,
    kCreateDevice = 0x10,
    kDeviceCaps = 0x11,
    kBasicCapability = 0x12,
    kAlphaBlend = 0x13,
    kEnumerateFormats = 0x14,
    kTextureFormats = 0x15,
    kDisplayMode = 0x18,
    kSavage = 0x1A,
};

/* the adapter identifier at 0x18C3AF48 (DDDEVICEIDENTIFIER2); its address is what 0x18C02000 returns */
struct AdapterIdentifier {
    char driver[0x200];
    char description[0x200];
    uint32_t driverVersionLow;
    uint32_t driverVersionHigh;
    uint32_t vendorId;
    uint32_t deviceId;          /* traced as "Chipset" */
    uint32_t subSysId;          /* traced as "BoardRevision" */
    uint32_t revision;          /* traced as "ChipsetRevision" */
    uint8_t deviceGuid[16];
    uint32_t whqlLevel;         /* traced as "Certification" */
};
static_assert(offsetof(AdapterIdentifier, driverVersionLow) == 0x400, "AdapterIdentifier::driverVersionLow");
static_assert(offsetof(AdapterIdentifier, whqlLevel) == 0x428, "AdapterIdentifier::whqlLevel");

inline AdapterIdentifier &Adapter()
{
    static AdapterIdentifier value = {};
    return value;
}
inline const void *IidDirectDraw7() { return constants::kIidDirectDraw7; }
inline const void *IidDirect3D7() { return constants::kIidDirect3D7; }
inline const void *IidHardwareDevice() { return constants::kIidHardwareDevice; }
/* the largest texture width of the probed device */
inline uint32_t &MaxTextureWidth() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x9C)); }

/* a COM method of `object`: vtable slot `slot`, stdcall */
template <class... Args>
uint32_t Com(void *object, int slot, Args... args)
{
    return reinterpret_cast<uint32_t(CC_STDCALL *)(void *, Args...)>((*static_cast<void ***>(object))[slot])(object, args...);
}

/* releases the COM object in the slot and clears it */
void Release(void *&object)
{
    if (object != nullptr) {
        Com(object, 2);
        object = nullptr;
    }
}

/* the success path's end of a surface wrapper: its slot 0 (no arguments), then the engine's delete */
void DestroyWrapper(GfxSurface *&surface)
{
    if (surface != nullptr) {
        reinterpret_cast<void(CC_THISCALL *)(void *)>((*reinterpret_cast<void ***>(surface))[0])(surface);
        GfxRuntime::Delete(surface);
        surface = nullptr;
    }
}

} /* namespace */

/* 0x18C01F20 (stdcall, ret 8): notes which of the four 16 bit texture formats exist: found[0] 555, [1] 565,
 * [2] 4444, [3] 1555; 1 goes on with the enumeration */
uint32_t CC_STDCALL HardwareProbe::NoteTextureFormat(const uint32_t *format, uint8_t *found)
{
    const uint32_t flags = format[1];
    if ((flags & 0xE0000) != 0 || format[2] != 0 || format[3] != 16)
        return 1;
    const uint32_t red = format[4], green = format[5], blue = format[6], alpha = format[7];
    if ((flags & 1) != 0) { /* DDPF_ALPHAPIXELS */
        if (red == 0xF00 && green == 0xF0 && blue == 0xF && alpha == 0xF000)
            found[2] = 1;
        if (red == 0x7C00 && green == 0x3E0 && blue == 0x1F && alpha == 0x8000)
            found[3] = 1;
    } else {
        if (red == 0x7C00 && green == 0x3E0 && blue == 0x1F && alpha == 0)
            found[0] = 1;
        if (red == 0xF800 && green == 0x7E0 && blue == 0x1F && alpha == 0)
            found[1] = 1;
    }
    return 1;
}

/* 0x18C01000 */
uint32_t HardwareProbe::Run(GfxDevice *dev, uint8_t *outFlag, uint32_t dwordAtCfgPlusOne, HWND hwnd)
{
    *outFlag = 0;
    GfxDevice::CreateFlag() = 0;
    if (DirectDrawGlobal() != nullptr) {
        GFX_TRACE("GFX ENGINE: DirectDraw already loaded");
        return kCreateFailed;
    }
    HMODULE ddraw = engine::winapi::kernel32::GetModuleHandleA("DDRAW");
    if (ddraw == nullptr) {
        GFX_TRACE("GFX ENGINE: Direct Draw is not accessible!");
        return kNoDirectDraw;
    }
    typedef uint32_t(CC_STDCALL *CreateExFn)(const void *guid, void **dd, const void *iid, void *outer);
    CreateExFn createEx = reinterpret_cast<CreateExFn>(
        engine::winapi::kernel32::GetProcAddress(ddraw, "DirectDrawCreateEx"));
    createEx = opengl::DirectDrawBackend::CreateEx(createEx);
    if (createEx == nullptr) {
        GFX_TRACE("GFX ENGINE: DirectDrawCreateEx not found! Interface 7 or higher not available!");
        return kNoCreateEx;
    }
    uint32_t hr = createEx(nullptr, reinterpret_cast<void **>(&dev->dd), IidDirectDraw7(), nullptr);
    if (hr != 0) {
        ReportError(hr, "CreateDirectDrawObject");
        return kCreateFailed;
    }
    DirectDrawGlobal() = dev->dd;

    /* the objects the probe makes: IDirectDraw7 (+0x34), IDirect3D7 (+0x10) and the device (+0x14) */
    void *&dd7 = reinterpret_cast<void *&>(dev->surface34);
    void *&d3d = reinterpret_cast<void *&>(dev->surface10);
    void *&d3dDevice = reinterpret_cast<void *&>(dev->surface14);

    /* every later failure releases through the device's cleanup */
    const auto failCall = [dev](uint32_t result, const char *what, ProbeError code) {
        GfxRuntime::DeviceCleanup(dev);
        ReportError(result, what);
        return code;
    };

    hr = Com(dev->dd, 0, IidDirectDraw7(), &dd7);
    if (hr != 0)
        return failCall(hr, "QueryInterface", kQueryDirectDraw);

    AdapterIdentifier &adapter = Adapter();
    if (Com(dd7, 27, &adapter, kHostIdentifier) == 0) { /* GetDeviceIdentifier */
        GFX_TRACE("GFX ENGINE: ---------------GfxAdapter Info---------------");
        GFX_TRACE("GFX ENGINE: ");
        GFX_TRACE("GFX ENGINE: Driver          : %s", adapter.driver);
        GFX_TRACE("GFX ENGINE: Description     : %s", adapter.description);
        GFX_TRACE("GFX ENGINE: DriverVersion   : %d", adapter.driverVersionLow, adapter.driverVersionHigh);
        GFX_TRACE("GFX ENGINE: Manufactorer    : %d", adapter.vendorId);
        GFX_TRACE("GFX ENGINE: Chipset         : %d", adapter.deviceId);
        GFX_TRACE("GFX ENGINE: ChipsetRevision : %d", adapter.revision);
        GFX_TRACE("GFX ENGINE: BoardRevision   : %d", adapter.subSysId);
        GFX_TRACE("GFX ENGINE: Certification   : %d", adapter.whqlLevel);
        GFX_TRACE("GFX ENGINE: ");
        GFX_TRACE("GFX ENGINE: ---------------------------------------------");
        GfxDevice::CreateFlag() = 1;
    }

    const bool fullscreen = static_cast<uint8_t>(dwordAtCfgPlusOne) != 0;
    hr = Com(dd7, 20, fullscreen ? hwnd : static_cast<HWND>(nullptr), fullscreen ? kCoopExclusive : kCoopNormal);
    if (hr != 0)
        return failCall(hr, "SetCooperativeLevel", kCooperativeLevel);
    if (fullscreen) {
        hr = Com(dd7, 21, RenderConfig().width, RenderConfig().height, 16u, 0u, 0u); /* SetDisplayMode */
        if (hr != 0) {
            /* bug of the original kept: this failure leaves DirectDraw loaded (no cleanup) */
            ReportError(hr, "SetDisplayMode");
            GFX_TRACE("GFX ENGINE: Couldn't set the requested resolution of %d x %d.", RenderConfig().width,
                      RenderConfig().height);
            return kDisplayMode;
        }
    }

    hr = Com(dd7, 0, IidDirect3D7(), &d3d);
    if (hr != 0)
        return failCall(hr, "QueryD3DInterface", kQueryDirect3D);

    dev->primarySurface = NewSurface(false);
    if (dev->primarySurface == nullptr) {
        GfxRuntime::DeviceCleanup(dev);
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return kPrimaryOrTestSurface;
    }
    void *target = RenderConfig().isNT4 != 0 ? static_cast<void *>(dev->dd) : dd7;
    hr = GfxSurfaceCalls::Create(dev->primarySurface, target, 0, 0, 1, 0, 0, 0, 1, 0,
                                 static_cast<uint8_t>(RenderConfig().fullscreen));
    if (hr != 0)
        return failCall(hr, "CreatePrimarySurface", kPrimarySurface);

    uint32_t pixelFormat = 0;
    hr = GfxSurfaceCalls::GetPixelFormat(dev->primarySurface, &pixelFormat);
    if (hr != 0)
        return failCall(hr, "RetrievePixelFormatFromPrimarySurface", kPixelFormat);

    dev->testSurface = NewSurface(false);
    if (dev->testSurface == nullptr) {
        GfxRuntime::DeviceCleanup(dev);
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return kNoTestWrapper;
    }
    hr = GfxSurfaceCalls::Create(dev->testSurface, dd7, 0x20, 0x20, 1, 1, 0, pixelFormat & 0xFF, 0, 0,
                                 static_cast<uint8_t>(RenderConfig().fullscreen));
    if (hr != 0)
        return failCall(hr, "CreateTestSurface", kPrimaryOrTestSurface);

    uint32_t bitDepth = 16;
    hr = GfxSurfaceCalls::GetBitDepth(dev->primarySurface, &bitDepth);
    if (hr != 0)
        return failCall(hr, "GetBitDepthWhileCapChecking", kBitDepth);
    int32_t width, height;
    hr = GfxSurfaceCalls::GetSize(dev->primarySurface, &width, &height);
    if (hr != 0)
        return failCall(hr, "GetSurfaceSizeWhileCapChecking", kCapsOrSize);

    uint32_t caps[0x17C / 4]; /* DDCAPS */
    caps[0] = sizeof(caps);
    const uint32_t primaryBytes = static_cast<uint32_t>(static_cast<int32_t>(bitDepth) / 8)
                                  * static_cast<uint32_t>(width) * static_cast<uint32_t>(height);
    hr = Com(dev->dd, 11, static_cast<void *>(caps), static_cast<void *>(nullptr)); /* GetCaps */
    if (hr != 0)
        return failCall(hr, "GetCapabilities", kCapsOrSize);
    if (caps[0x3C / 4] + primaryBytes < kMinVideoMemory) { /* dwVidMemTotal */
        GfxRuntime::DeviceCleanup(dev);
        GFX_TRACE("GFX ENGINE: Not enough video memory available!");
        return kVideoMemory;
    }
    const uint32_t hal = caps[1];
    const uint32_t other = caps[0x13C / 4];
    if (!((hal & kCapsBlt) != 0 && (hal & kCapsBltColorFill) != 0)
        && !((other & kCapsBlt) != 0 && (other & kCapsBltColorFill) != 0)) {
        GfxRuntime::DeviceCleanup(dev);
        GFX_TRACE("GFX ENGINE: Needed blit capabilities are not supported!");
        return kBlitCaps;
    }
    if ((hal & kCapsColorKey) == 0) {
        GfxRuntime::DeviceCleanup(dev);
        GFX_TRACE("GFX ENGINE: Color keying is not in all needed blit modes available!");
        return kColorKeyCaps;
    }

    /* IDirect3D7::CreateDevice on the test surface */
    hr = Com(d3d, 4, IidHardwareDevice(), reinterpret_cast<void *>(GfxSurfaceCalls::Inner(dev->testSurface)), &d3dDevice);
    if (hr != 0)
        return failCall(hr, "CreateCheckDevice", kCreateDevice);

    uint32_t desc[0xEC / 4]; /* D3DDEVICEDESC7 */
    desc[1] = 0x38;          /* the sizes of the two D3DPRIMCAPS */
    desc[0x3C / 4] = 0x38;
    hr = Com(d3dDevice, 3, static_cast<void *>(desc)); /* GetCaps */
    if (hr != 0)
        return failCall(hr, "Get3dCaps", kDeviceCaps);
    const uint32_t maxTextureWidth = desc[0x84 / 4];
    if ((desc[0] & kDeviceTextureCaps) != kDeviceTextureCaps || (desc[0x74 / 4] & kRenderDepth16) == 0
        || desc[0x7C / 4] > 128 || desc[0x80 / 4] > 128 || maxTextureWidth < 256) {
        GfxRuntime::DeviceCleanup(dev);
        GFX_TRACE("GFX ENGINE: A needed basic capability for the hardware renderer is unsupported!");
        return kBasicCapability;
    }

    *outFlag = maxTextureWidth >= 512 ? 1 : 0;
    if (adapter.deviceId == kChipsetPermedia2) {
        *outFlag = 0;
        GFX_TRACE("GFX ENGINE: No HWO rendering with permedia2 chipset!");
    }
    MaxTextureWidth() = maxTextureWidth;
    if ((desc[0x50 / 4] & kNeededDestBlend) == 0) { /* dpcTriCaps.dwDestBlendCaps */
        GfxRuntime::DeviceCleanup(dev);
        GFX_TRACE("GFX ENGINE: Needed alpha blend capabilities for hardware rendering unsupported!");
        return kAlphaBlend;
    }

    uint8_t found[4] = {0, 0, 0, 0};
    hr = Com(d3dDevice, 4, &HardwareProbe::NoteTextureFormat, static_cast<void *>(found)); /* EnumTextureFormats */
    if (hr != 0) {
        GfxRuntime::DeviceCleanup(dev);
        *outFlag = 0;
        ReportError(hr, "EnumerateTextureFormats");
        return kEnumerateFormats;
    }
    if (found[0] == 0 && found[1] == 0) {
        GfxRuntime::DeviceCleanup(dev);
        *outFlag = 0;
        GFX_TRACE("GFX ENGINE: The needed texture formats are not supported by the hardware!");
        return kTextureFormats;
    }
    if (found[2] == 0) {
        *outFlag = 0;
        GFX_TRACE("GFX ENGINE: The needed 4444 format are not supported by the hardware!");
    }
    for (uint32_t savage : kChipsetSavage) {
        if (adapter.deviceId == savage) {
            *outFlag = 0;
            GfxRuntime::DeviceCleanup(dev);
            GFX_TRACE("GFX ENGINE: Savage chipset detected!");
            return kSavage;
        }
    }

    Release(d3dDevice);
    DestroyWrapper(dev->primarySurface);
    DestroyWrapper(dev->testSurface);
    Release(d3d);
    Release(dd7);
    return kOk;
}

/* the thiscall entry the hook installs at 0x18C01000 (ret 0xC) */
uint32_t CC_THISCALL S4R_HardwareProbe_Run(GfxDevice *dev, uint8_t *outFlag, uint32_t dwordAtCfgPlusOne, HWND hwnd)
{
    return HardwareProbe::Run(dev, outFlag, dwordAtCfgPlusOne, hwnd);
}

} /* namespace engine::gfxengine */
