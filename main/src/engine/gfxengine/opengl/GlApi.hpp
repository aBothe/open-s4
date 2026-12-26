/*
 * GlApi.hpp - GlApi: the OpenGL calls above 1.1 (framebuffer objects, secondary colour) and the constants that
 * GL/gl.h lacks. Loaded from the current context. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_GLAPI_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_GLAPI_HPP

#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>

namespace engine::gfxengine::opengl {

struct GlApi {
    static constexpr GLenum kBgra = 0x80E1;
    static constexpr GLenum kUnsignedShort565 = 0x8363;
    static constexpr GLenum kUnsignedInt8888Rev = 0x8367;
    static constexpr GLenum kUnsignedShort1555Rev = 0x8366;
    static constexpr GLenum kUnsignedShort4444Rev = 0x8365;
    static constexpr GLint kRgb8 = 0x8051;
    static constexpr GLint kClampToEdge = 0x812F;
    static constexpr GLenum kFramebuffer = 0x8D40;
    static constexpr GLenum kColorAttachment0 = 0x8CE0;
    static constexpr GLenum kFramebufferComplete = 0x8CD5;
    static constexpr GLenum kReadFramebuffer = 0x8CA8;
    static constexpr GLenum kDrawFramebuffer = 0x8CA9;
    static constexpr GLenum kColorSum = 0x8458;
    static constexpr GLenum kSecondaryColorArray = 0x845E;
    static constexpr GLint kCombine = 0x8570;
    static constexpr GLenum kCombineRgb = 0x8571;
    static constexpr GLenum kCombineAlpha = 0x8572;
    static constexpr GLenum kSource0Rgb = 0x8580;
    static constexpr GLenum kSource1Rgb = 0x8581;
    static constexpr GLenum kSource0Alpha = 0x8588;
    static constexpr GLint kPrimaryColor = 0x8577;

    void(APIENTRY *genFramebuffers)(GLsizei, GLuint *);
    void(APIENTRY *deleteFramebuffers)(GLsizei, const GLuint *);
    void(APIENTRY *bindFramebuffer)(GLenum, GLuint);
    GLenum(APIENTRY *checkFramebufferStatus)(GLenum);
    void(APIENTRY *framebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
    void(APIENTRY *blitFramebuffer)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum);
    void(APIENTRY *secondaryColorPointer)(GLint, GLenum, GLsizei, const void *);

    /* compatibility with OpenGL before 2.0, see quirks/PowerOfTwoTextureQuirk.hpp */
    bool powerOfTwoTexturesOnly;

    /* the calls of the current context; a pointer is NULL when the driver lacks the function.
     * A context must be current */
    static const GlApi &Get();
};

} // namespace engine::gfxengine::opengl

#endif
