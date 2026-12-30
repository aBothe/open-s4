/* GpuImage.cpp - see GpuImage.hpp. Texture row 0 is surface row 0, so nothing is turned upside down. */
#include "engine/gfxengine/opengl/hardware/GpuImage.hpp"
#include "engine/gfxengine/opengl/GlApi.hpp"
#include "engine/gfxengine/opengl/GlContext.hpp"
#include "engine/gfxengine/opengl/PixelTransfer.hpp"

/* GameStart.cpp (declared in s4.h, which does not go with GL/gl.h) */
void S4R_Log(const char *fmt, ...);

namespace engine::gfxengine::opengl {

namespace {

struct Layout {
    GLint internal;
    GLenum format, type;
};

Layout LayoutOf(const SurfacePixels &pixels)
{
    if (pixels.alphaMask == 0xF000)
        return {GL_RGBA4, GlApi::kBgra, GlApi::kUnsignedShort4444Rev};
    if (pixels.alphaMask == 0x8000)
        return {GL_RGB5_A1, GlApi::kBgra, GlApi::kUnsignedShort1555Rev};
    if (pixels.greenMask == 0x3E0)
        return {GlApi::kRgb8, GlApi::kBgra, GlApi::kUnsignedShort1555Rev};
    /* GL_RGB565 as an internal format needs OpenGL 4.1; 8 bits a channel hold every 565 value exactly */
    return {GlApi::kRgb8, GL_RGB, GlApi::kUnsignedShort565};
}

/* one line in the log for the first thing the driver rejects: the picture stays white or black then */
void ReportOnce(const char *what, unsigned code, GLint internal, const SurfacePixels &pixels)
{
    static bool reported = false;
    if (reported)
        return;
    reported = true;
    S4R_Log("OpenGL: %s 0x%04X (internal format 0x%04X, %u x %u)", what, code, static_cast<unsigned>(internal),
            pixels.width, pixels.height);
}

} /* namespace */

void GpuImage::BeforeCpuAccess(const SurfacePixels &pixels, bool replaced)
{
    if (!gpuNewer)
        return;
    gpuNewer = false;
    if (replaced || generation != GlContext::Instance().Generation() || !BindTarget(pixels))
        return;
    const Layout layout = LayoutOf(pixels);
    glPixelStorei(GL_PACK_ALIGNMENT, 2);
    glPixelStorei(GL_PACK_ROW_LENGTH, static_cast<GLint>(pixels.pitch / 2));
    glReadPixels(0, 0, pixels.width, pixels.height, layout.format, layout.type, pixels.bits);
    GlApi::Get().bindFramebuffer(GlApi::kFramebuffer, 0);
}

unsigned GpuImage::Texture(const SurfacePixels &pixels)
{
    const uint32_t current = GlContext::Instance().Generation();
    const bool fresh = generation != current;
    if (fresh) {
        generation = current;
        framebuffer = 0;
        glGenTextures(1, &texture);
    }
    glBindTexture(GL_TEXTURE_2D, texture);
    if (fresh || cpuNewer) {
        const Layout layout = LayoutOf(pixels);
        const void *data = pixels.bits;
        GLenum format = layout.format, type = layout.type;
        GLint rowPixels = static_cast<GLint>(pixels.pitch / 2);
        /* a picture without alpha is widened here: see PixelTransfer */
        if (pixels.alphaMask == 0 && pixels.bits != nullptr) {
            data = PixelTransfer::Widen(reinterpret_cast<const uint16_t *>(pixels.bits), pixels.pitch / 2, pixels.width,
                                        pixels.height, pixels.greenMask == 0x3E0);
            format = GlApi::kBgra;
            type = GlApi::kUnsignedInt8888Rev;
            rowPixels = 0;
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, rowPixels);
        if (fresh) {
            glGetError(); /* drop what is left of earlier calls */
            glTexImage2D(GL_TEXTURE_2D, 0, layout.internal, pixels.width, pixels.height, 0, format, type, data);
            const GLenum error = glGetError();
            if (error != GL_NO_ERROR)
                ReportOnce("texture rejected, error", error, layout.internal, pixels);
        } else {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, pixels.width, pixels.height, format, type, data);
        }
        cpuNewer = false;
    }
    return texture;
}

void GpuImage::Write(const SurfacePixels &pixels, const RECT &area, const uint16_t *source, uint32_t rowPixels)
{
    Texture(pixels);
    const Layout layout = LayoutOf(pixels);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, static_cast<GLint>(rowPixels));
    glTexSubImage2D(GL_TEXTURE_2D, 0, area.left, area.top, area.right - area.left, area.bottom - area.top,
                    layout.format, layout.type, source);
}

bool GpuImage::Lost() const { return generation != GlContext::Instance().Generation(); }

bool GpuImage::BindTarget(const SurfacePixels &pixels)
{
    const GlApi &gl = GlApi::Get();
    if (gl.bindFramebuffer == nullptr)
        return false;
    /* a framebuffer without complete texture filtering state is fine: nothing samples it while it is bound */
    Texture(pixels);
    if (framebuffer == 0) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl.genFramebuffers(1, &framebuffer);
        gl.bindFramebuffer(GlApi::kFramebuffer, framebuffer);
        gl.framebufferTexture2D(GlApi::kFramebuffer, GlApi::kColorAttachment0, GL_TEXTURE_2D, texture, 0);
        const GLenum status = gl.checkFramebufferStatus(GlApi::kFramebuffer);
        if (status != GlApi::kFramebufferComplete) {
            ReportOnce("framebuffer incomplete, status", status, LayoutOf(pixels).internal, pixels);
            gl.bindFramebuffer(GlApi::kFramebuffer, 0);
            gl.deleteFramebuffers(1, &framebuffer);
            framebuffer = 0;
            return false;
        }
    } else {
        gl.bindFramebuffer(GlApi::kFramebuffer, framebuffer);
    }
    return true;
}

bool GpuImage::OnGpu() const
{
    return gpuNewer && generation == GlContext::Instance().Generation() && wglGetCurrentContext() != NULL;
}

bool GpuImage::Blit(const SurfacePixels &pixels, const RECT &dest, GpuImage &source, const SurfacePixels &sourcePixels,
                    const RECT &from, bool replaced)
{
    const GlApi &gl = GlApi::Get();
    if (gl.blitFramebuffer == nullptr || !source.BindTarget(sourcePixels))
        return false;
    if (replaced)
        cpuNewer = false; /* no upload of pixels that are about to go */
    if (!BindTarget(pixels))
        return false;
    cpuNewer = false;
    gl.bindFramebuffer(GlApi::kReadFramebuffer, source.framebuffer);
    gl.bindFramebuffer(GlApi::kDrawFramebuffer, framebuffer);
    glDisable(GL_SCISSOR_TEST);
    gl.blitFramebuffer(from.left, from.top, from.right, from.bottom, dest.left, dest.top, dest.right, dest.bottom,
                       GL_COLOR_BUFFER_BIT, GL_NEAREST);
    gl.bindFramebuffer(GlApi::kFramebuffer, 0);
    gpuNewer = true;
    return true;
}

bool GpuImage::Move(const SurfacePixels &pixels, const RECT &dest, const RECT &from)
{
    static unsigned spare = 0, spareFramebuffer = 0;
    static uint32_t spareGeneration = 0, spareWidth = 0, spareHeight = 0;

    const GlApi &gl = GlApi::Get();
    if (gl.blitFramebuffer == nullptr || !BindTarget(pixels))
        return false;
    /* a blit whose source and destination overlap is undefined: the pixels go through a spare picture */
    const uint32_t current = GlContext::Instance().Generation();
    if (spareGeneration != current) {
        spareGeneration = current;
        spareWidth = spareHeight = 0;
        glGenTextures(1, &spare);
        gl.genFramebuffers(1, &spareFramebuffer);
    }
    if (pixels.width > spareWidth || pixels.height > spareHeight) {
        spareWidth = pixels.width > spareWidth ? pixels.width : spareWidth;
        spareHeight = pixels.height > spareHeight ? pixels.height : spareHeight;
        glBindTexture(GL_TEXTURE_2D, spare);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glTexImage2D(GL_TEXTURE_2D, 0, GlApi::kRgb8, spareWidth, spareHeight, 0, GlApi::kBgra, GL_UNSIGNED_BYTE,
                     nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl.bindFramebuffer(GlApi::kFramebuffer, spareFramebuffer);
        gl.framebufferTexture2D(GlApi::kFramebuffer, GlApi::kColorAttachment0, GL_TEXTURE_2D, spare, 0);
        if (gl.checkFramebufferStatus(GlApi::kFramebuffer) != GlApi::kFramebufferComplete) {
            spareWidth = spareHeight = 0;
            gl.bindFramebuffer(GlApi::kFramebuffer, 0);
            return false;
        }
    }
    glDisable(GL_SCISSOR_TEST);
    gl.bindFramebuffer(GlApi::kReadFramebuffer, framebuffer);
    gl.bindFramebuffer(GlApi::kDrawFramebuffer, spareFramebuffer);
    gl.blitFramebuffer(from.left, from.top, from.right, from.bottom, from.left, from.top, from.right, from.bottom,
                       GL_COLOR_BUFFER_BIT, GL_NEAREST);
    gl.bindFramebuffer(GlApi::kReadFramebuffer, spareFramebuffer);
    gl.bindFramebuffer(GlApi::kDrawFramebuffer, framebuffer);
    gl.blitFramebuffer(from.left, from.top, from.right, from.bottom, dest.left, dest.top, dest.right, dest.bottom,
                       GL_COLOR_BUFFER_BIT, GL_NEAREST);
    gl.bindFramebuffer(GlApi::kFramebuffer, 0);
    gpuNewer = true;
    return true;
}

bool GpuImage::Draw(const SurfacePixels &pixels, const RECT &dest, const RECT &clip, const uint16_t *source,
                    uint32_t sourcePitch, const RECT &from, bool keyed, uint16_t key)
{
    static unsigned scratch = 0;
    static uint32_t scratchGeneration = 0, scratchWidth = 0, scratchHeight = 0;
    static uint32_t *converted = nullptr;
    static uint32_t capacity = 0;

    const uint32_t width = from.right - from.left, height = from.bottom - from.top;
    if (width * height > capacity) {
        delete[] converted;
        capacity = width * height;
        converted = new uint32_t[capacity];
    }
    /* to 8 bits a channel, with the key colour transparent; the 16 bit target gets the same value back */
    const bool five = pixels.greenMask == 0x3E0;
    for (uint32_t y = 0; y < height; ++y) {
        const uint16_t *in = reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(source)
                                                                + (from.top + y) * sourcePitch) + from.left;
        for (uint32_t x = 0; x < width; ++x) {
            const uint32_t p = in[x];
            const uint32_t r = (p >> (five ? 10 : 11)) & 0x1F, b = p & 0x1F;
            const uint32_t g = five ? (p >> 5) & 0x1F : (p >> 5) & 0x3F;
            const uint32_t green = five ? (g << 3 | g >> 2) : (g << 2 | g >> 4);
            const uint32_t alpha = keyed && p == key ? 0u : 0xFF000000u;
            converted[y * width + x] = alpha | (r << 3 | r >> 2) << 16 | green << 8 | (b << 3 | b >> 2);
        }
    }
    if (!BindTarget(pixels))
        return false;

    const uint32_t current = GlContext::Instance().Generation();
    if (scratchGeneration != current) {
        scratchGeneration = current;
        scratchWidth = scratchHeight = 0;
        glGenTextures(1, &scratch);
    }
    glBindTexture(GL_TEXTURE_2D, scratch);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    if (width > scratchWidth || height > scratchHeight) {
        scratchWidth = width > scratchWidth ? width : scratchWidth;
        scratchHeight = height > scratchHeight ? height : scratchHeight;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, scratchWidth, scratchHeight, 0, GlApi::kBgra, GL_UNSIGNED_BYTE,
                     nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GlApi::kBgra, GL_UNSIGNED_BYTE, converted);

    glViewport(0, 0, pixels.width, pixels.height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, pixels.width, 0.0, pixels.height, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glEnable(GL_SCISSOR_TEST);
    glScissor(clip.left, clip.top, clip.right - clip.left, clip.bottom - clip.top);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);
    const float u = static_cast<float>(width) / scratchWidth, v = static_cast<float>(height) / scratchHeight;
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2i(dest.left, dest.top);
    glTexCoord2f(u, 0.0f);
    glVertex2i(dest.right, dest.top);
    glTexCoord2f(u, v);
    glVertex2i(dest.right, dest.bottom);
    glTexCoord2f(0.0f, v);
    glVertex2i(dest.left, dest.bottom);
    glEnd();
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_SCISSOR_TEST);
    GlApi::Get().bindFramebuffer(GlApi::kFramebuffer, 0);
    gpuNewer = true;
    return true;
}

bool GpuImage::Fill(const SurfacePixels &pixels, const RECT &rect, uint16_t colour)
{
    if (!BindTarget(pixels))
        return false;
    const bool five = pixels.greenMask == 0x3E0;
    const float red = static_cast<float>((colour >> (five ? 10 : 11)) & 0x1F) / 31.0f;
    const float green = five ? static_cast<float>((colour >> 5) & 0x1F) / 31.0f
                             : static_cast<float>((colour >> 5) & 0x3F) / 63.0f;
    const float blue = static_cast<float>(colour & 0x1F) / 31.0f;
    glEnable(GL_SCISSOR_TEST);
    glScissor(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
    glClearColor(red, green, blue, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    GlApi::Get().bindFramebuffer(GlApi::kFramebuffer, 0);
    gpuNewer = true;
    return true;
}

void GpuImage::Free()
{
    if (texture != 0 && generation == GlContext::Instance().Generation() && wglGetCurrentContext() != NULL) {
        if (framebuffer != 0)
            GlApi::Get().deleteFramebuffers(1, &framebuffer);
        glDeleteTextures(1, &texture);
    }
    texture = framebuffer = 0;
    generation = 0;
}

} // namespace engine::gfxengine::opengl
