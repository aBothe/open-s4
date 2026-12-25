/* SoftDirect3DDevice7.cpp - see SoftDirect3DDevice7.hpp. */
#include "engine/gfxengine/opengl/hardware/SoftDirect3DDevice7.hpp"
#include <string.h>
#include "engine/gfxengine/opengl/GlApi.hpp"
#include "engine/gfxengine/opengl/GlContext.hpp"
#include "engine/gfxengine/opengl/SoftDisplay.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftSurface.hpp"

namespace engine::gfxengine::opengl {

namespace {

constexpr DWORD kTransformedVertexFormat = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1;
constexpr DWORD kMaxTextureSize = 2048;

/* a vertex of kTransformedVertexFormat */
struct Vertex {
    float x, y, z, rhw;
    uint32_t diffuse, specular;
    float u, v;
};
static_assert(sizeof(Vertex) == 0x20, "Vertex");

GLenum Factor(DWORD blend)
{
    switch (blend) {
    case D3DBLEND_ZERO: return GL_ZERO;
    case D3DBLEND_SRCCOLOR: return GL_SRC_COLOR;
    case D3DBLEND_INVSRCCOLOR: return GL_ONE_MINUS_SRC_COLOR;
    case D3DBLEND_SRCALPHA: return GL_SRC_ALPHA;
    case D3DBLEND_INVSRCALPHA: return GL_ONE_MINUS_SRC_ALPHA;
    default: return GL_ONE;
    }
}

DDPIXELFORMAT Format(DWORD flags, DWORD red, DWORD green, DWORD blue, DWORD alpha)
{
    DDPIXELFORMAT format = {};
    format.dwSize = sizeof format;
    format.dwFlags = DDPF_RGB | flags;
    format.dwRGBBitCount = 16;
    format.dwRBitMask = red;
    format.dwGBitMask = green;
    format.dwBBitMask = blue;
    format.dwRGBAlphaBitMask = alpha;
    return format;
}

} /* namespace */

SoftDirect3DDevice7::SoftDirect3DDevice7(SoftSurface *renderTarget) : target(renderTarget) { target->AddRef(); }

HRESULT WINAPI SoftDirect3DDevice7::QueryInterface(REFIID, void **out)
{
    *out = NULL;
    return E_NOINTERFACE;
}

ULONG WINAPI SoftDirect3DDevice7::AddRef() { return ++references; }

ULONG WINAPI SoftDirect3DDevice7::Release()
{
    const ULONG left = --references;
    if (left == 0) {
        SetTexture(0, NULL);
        target->Release();
        delete this;
    }
    return left;
}

HRESULT WINAPI SoftDirect3DDevice7::GetCaps(D3DDEVICEDESC7 *desc)
{
    memset(desc, 0, sizeof *desc);
    desc->dwDevCaps = D3DDEVCAPS_TEXTUREVIDEOMEMORY | D3DDEVCAPS_DRAWPRIMTLVERTEX;
    desc->dpcTriCaps.dwSize = sizeof desc->dpcTriCaps;
    desc->dpcLineCaps.dwSize = sizeof desc->dpcLineCaps;
    desc->dpcTriCaps.dwSrcBlendCaps = ~0u;
    desc->dpcTriCaps.dwDestBlendCaps = ~0u;
    desc->dwDeviceRenderBitDepth = DDBD_16;
    desc->dwMinTextureWidth = desc->dwMinTextureHeight = 1;
    desc->dwMaxTextureWidth = desc->dwMaxTextureHeight = kMaxTextureSize;
    return D3D_OK;
}

HRESULT WINAPI SoftDirect3DDevice7::EnumTextureFormats(LPD3DENUMPIXELFORMATSCALLBACK callback, void *context)
{
    DDPIXELFORMAT formats[] = {
        Format(0, 0x7C00, 0x3E0, 0x1F, 0),
        Format(0, 0xF800, 0x7E0, 0x1F, 0),
        Format(DDPF_ALPHAPIXELS, 0xF00, 0xF0, 0xF, 0xF000),
        Format(DDPF_ALPHAPIXELS, 0x7C00, 0x3E0, 0x1F, 0x8000),
    };
    for (DDPIXELFORMAT &format : formats)
        if (callback(&format, context) == D3DENUMRET_CANCEL)
            break;
    return D3D_OK;
}

HRESULT WINAPI SoftDirect3DDevice7::BeginScene() { return D3D_OK; }
HRESULT WINAPI SoftDirect3DDevice7::EndScene() { return D3D_OK; }

/* only TextureBatch asks, to wait for the Windows Direct3D 7 layer; here there is nothing to wait for, and reading the
 * target back would cost a copy of the whole picture */
HRESULT WINAPI SoftDirect3DDevice7::GetRenderTarget(IDirectDrawSurface7 **) { return E_NOTIMPL; }

HRESULT WINAPI SoftDirect3DDevice7::SetViewport(D3DVIEWPORT7 *data)
{
    viewport = *data;
    return D3D_OK;
}

HRESULT WINAPI SoftDirect3DDevice7::SetRenderState(D3DRENDERSTATETYPE state, DWORD value)
{
    switch (state) {
    case D3DRENDERSTATE_ALPHABLENDENABLE: blend = value != 0; break;
    case D3DRENDERSTATE_SRCBLEND: sourceBlend = value; break;
    case D3DRENDERSTATE_DESTBLEND: destBlend = value; break;
    case D3DRENDERSTATE_SPECULARENABLE: specular = value != 0; break;
    default: break; /* culling, perspective, depth and shading: flat triangles need none of them */
    }
    return D3D_OK;
}

HRESULT WINAPI SoftDirect3DDevice7::SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE state, DWORD value)
{
    if (stage != 0)
        return D3D_OK;
    if (state == D3DTSS_ADDRESS)
        wrap = value == D3DTADDRESS_WRAP;
    else if (state == D3DTSS_MAGFILTER)
        linearMag = value == D3DTFG_LINEAR;
    else if (state == D3DTSS_MINFILTER)
        linearMin = value == D3DTFN_LINEAR;
    return D3D_OK;
}

HRESULT WINAPI SoftDirect3DDevice7::SetTexture(DWORD stage, IDirectDrawSurface7 *surface)
{
    if (stage != 0)
        return D3D_OK;
    SoftSurface *next = static_cast<SoftSurface *>(surface);
    if (next != NULL)
        next->AddRef();
    if (texture != NULL)
        texture->Release();
    texture = next;
    return D3D_OK;
}

HRESULT WINAPI SoftDirect3DDevice7::Load(IDirectDrawSurface7 *destination, POINT *point, IDirectDrawSurface7 *source,
                                         RECT *rect, DWORD)
{
    if (destination == NULL || source == NULL)
        return E_INVALIDARG;
    const DWORD x = point ? point->x : 0, y = point ? point->y : 0;
    return destination->BltFast(x, y, source, rect, 0);
}

HRESULT WINAPI SoftDirect3DDevice7::DrawPrimitive(D3DPRIMITIVETYPE type, DWORD fvf, void *vertices, DWORD count, DWORD)
{
    if (type != D3DPT_TRIANGLELIST || fvf != kTransformedVertexFormat)
        return E_NOTIMPL;
    if (count < 3 || !GlContext::Instance().Use(SoftDisplay::Instance().Window()))
        return D3D_OK;
    const GlApi &gl = GlApi::Get();
    if (!target->BindAsTarget())
        return E_FAIL;

    const uint32_t width = target->Width(), height = target->Height();
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, width, 0.0, height, -1.0, 1.0); /* y is not turned: texture row 0 is surface row 0 */
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    /* Direct3D 7 has pixel centres at whole numbers; the little less than a half makes a centre that lies on a left
     * or top edge count as inside, as Direct3D does */
    glTranslatef(0.5f - 1.0f / 64.0f, 0.5f - 1.0f / 64.0f, 0.0f);
    glEnable(GL_SCISSOR_TEST);
    glScissor(viewport.dwX, viewport.dwY, viewport.dwWidth, viewport.dwHeight);

    const Vertex *first = static_cast<const Vertex *>(vertices);
    if (texture != NULL) {
        texture->BindAsTexture();
        glEnable(GL_TEXTURE_2D);
        const GLint address = wrap ? GL_REPEAT : GlApi::kClampToEdge;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, address);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, address);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linearMag ? GL_LINEAR : GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, linearMin ? GL_LINEAR : GL_NEAREST);
        /* Direct3D's default stage: colour texture * diffuse, alpha from the texture alone */
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GlApi::kCombine);
        glTexEnvi(GL_TEXTURE_ENV, GlApi::kCombineRgb, GL_MODULATE);
        glTexEnvi(GL_TEXTURE_ENV, GlApi::kSource0Rgb, GL_TEXTURE);
        glTexEnvi(GL_TEXTURE_ENV, GlApi::kSource1Rgb, GlApi::kPrimaryColor);
        glTexEnvi(GL_TEXTURE_ENV, GlApi::kCombineAlpha, GL_REPLACE);
        glTexEnvi(GL_TEXTURE_ENV, GlApi::kSource0Alpha, GL_TEXTURE);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glTexCoordPointer(2, GL_FLOAT, sizeof(Vertex), &first->u);
    } else {
        glDisable(GL_TEXTURE_2D);
    }
    if (blend) {
        glEnable(GL_BLEND);
        glBlendFunc(Factor(sourceBlend), Factor(destBlend));
    } else {
        glDisable(GL_BLEND);
    }
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, sizeof(Vertex), &first->x);
    glEnableClientState(GL_COLOR_ARRAY);
    glColorPointer(GlApi::kBgra, GL_UNSIGNED_BYTE, sizeof(Vertex), &first->diffuse);
    const bool addSpecular = specular && gl.secondaryColorPointer != nullptr;
    if (addSpecular) {
        glEnable(GlApi::kColorSum);
        glEnableClientState(GlApi::kSecondaryColorArray);
        gl.secondaryColorPointer(GlApi::kBgra, GL_UNSIGNED_BYTE, sizeof(Vertex), &first->specular);
    }

    glDrawArrays(GL_TRIANGLES, 0, count - count % 3);

    if (addSpecular) {
        glDisableClientState(GlApi::kSecondaryColorArray);
        glDisable(GlApi::kColorSum);
    }
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    gl.bindFramebuffer(GlApi::kFramebuffer, 0);
    target->Drawn();
    return D3D_OK;
}

} // namespace engine::gfxengine::opengl
