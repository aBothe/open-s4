/* GlApi.cpp - see GlApi.hpp. */
#include "engine/gfxengine/opengl/GlApi.hpp"
#include "engine/gfxengine/opengl/GlContext.hpp"
#include "engine/gfxengine/opengl/quirks/PowerOfTwoTextureQuirk.hpp"

namespace engine::gfxengine::opengl {

namespace {

template <class Fn>
void Load(Fn &function, const char *name)
{
    function = reinterpret_cast<Fn>(reinterpret_cast<void *>(wglGetProcAddress(name)));
}

} /* namespace */

const GlApi &GlApi::Get()
{
    static GlApi api;
    static uint32_t generation = 0;
    if (generation != GlContext::Instance().Generation()) {
        generation = GlContext::Instance().Generation();
        Load(api.genFramebuffers, "glGenFramebuffers");
        Load(api.deleteFramebuffers, "glDeleteFramebuffers");
        Load(api.bindFramebuffer, "glBindFramebuffer");
        Load(api.checkFramebufferStatus, "glCheckFramebufferStatus");
        Load(api.framebufferTexture2D, "glFramebufferTexture2D");
        Load(api.blitFramebuffer, "glBlitFramebuffer");
        Load(api.secondaryColorPointer, "glSecondaryColorPointer");
        api.powerOfTwoTexturesOnly = quirks::PowerOfTwoTextureQuirk::Applies();
    }
    return api;
}

} // namespace engine::gfxengine::opengl
