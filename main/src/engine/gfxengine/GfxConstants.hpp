/*
 * GfxConstants.hpp - the constants of GfxEngine.dll's read-only data that the code reads. The floats are written in
 * hexadecimal so that their bits are the original's.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXCONSTANTS_HPP
#define S4R_ENGINE_GFXENGINE_GFXCONSTANTS_HPP

#include <stdint.h>

namespace engine::gfxengine::constants {

inline constexpr float kScale165 = 0x1.a66666p+0f; /* 1.64999998; 0x18C310D0 (and the other 1.65 constants) */
inline constexpr float kViewScaleBase = 0x1p+8f; /* 256; 0x18C31138 */
inline constexpr float kSixBitScale = 0x1.f9f9fap-3f; /* 0.247058824; 0x18C331A0 */
inline constexpr float kFiveBitScale = 0x1.f1f1f2p-4f; /* 0.121568628; 0x18C331A4 */
inline constexpr float kScreenRowFactor = 0x1.8p+3f; /* 12; 0x18C331B4 */
inline constexpr float kHalf = 0x1p-1f; /* 0.5; 0x18C331B8 */
inline constexpr float kPictureSizeLimit = 0x1p+0f; /* 1; 0x18C331BC */
inline constexpr float kCameraScale = 0x1.555556p-21f; /* 6.35782897e-07; 0x18C33458 */
inline constexpr float kThirtySecond = 0x1p-5f; /* 0.03125; 0x18C3345C */
inline constexpr float kNegativeThirtySecond = -0x1p-5f; /* -0.03125; 0x18C33460 */
inline constexpr float kScreenColumnFactor = 0x1.8p+4f; /* 24; 0x18C33464 */
inline constexpr float kConstantC1 = 0x1.8p-1f; /* 0.75; 0x18C33468 */
inline constexpr float kZero = 0x0p+0f; /* 0; 0x18C336C8 */
inline constexpr float kNegativeSixtyThreeOver255 = -0x1.f9f9fap-3f; /* -0.247058824; 0x18C337A0 */
inline constexpr float kNegativeThirtyOneOver255 = -0x1.f1f1f2p-4f; /* -0.121568628; 0x18C337A4 */
inline constexpr float kMiniMapWidth160 = 0x1.4p+7f; /* 160; 0x18C337A8 */
inline constexpr float kEight = 0x1p+3f; /* 8; 0x18C337AC */
inline constexpr float kOneOver160 = 0x1.99999ap-8f; /* 0.00625000009; 0x18C337B0 */
inline constexpr float kOriginScale = 0x1p-16f; /* 1.52587891e-05; 0x18C33858 */
inline constexpr float kConstantC2 = -0x1.4p+2f; /* -5; 0x18C3385C */
inline constexpr float kRowScale = 0x1.4p+3f; /* 10; 0x18C33860 */
inline constexpr float kColumnStep = 0x1p-3f; /* 0.125; 0x18C3396C */
inline constexpr float kColumnBase = 0x1p-4f; /* 0.0625; 0x18C33970 */
inline constexpr float kColumnFactor = 0x1.a66666p+0f; /* 1.64999998; 0x18C33974 */
inline constexpr float kColumnThreshold = 0x0p+0f; /* 0; 0x18C33978 */
inline constexpr float kColumnScale = 0x1p+0f; /* 1; 0x18C3397C */

inline constexpr int32_t kCameraMaxWidth = 210; /* 0x18C333E4 */
inline constexpr int32_t kCameraMaxHeight = 256; /* 0x18C333E8 */
inline constexpr int32_t kDitherMask = 8; /* 0x18C337BC */

/* interface ids of the DirectDraw and Direct3D calls */
inline constexpr uint8_t kIidDirectDraw7[16] = { /* 0x18C355E8 */
    0xC0, 0x5E, 0xE6, 0x15, 0x9C, 0x3B, 0xD2, 0x11, 0xB9, 0x2F, 0x00, 0x60, 0x97, 0x97, 0xEA, 0x5B};
inline constexpr uint8_t kIidDirect3D7[16] = { /* 0x18C353D8 */
    0x77, 0x9E, 0x04, 0xF5, 0x61, 0x48, 0xD2, 0x11, 0xA4, 0x07, 0x00, 0xA0, 0xC9, 0x06, 0x29, 0xA8};
inline constexpr uint8_t kIidHardwareDevice[16] = { /* 0x18C353A8 */
    0xE0, 0x3D, 0xE6, 0x84, 0xAA, 0x46, 0xCF, 0x11, 0x81, 0x6F, 0x00, 0x00, 0xC0, 0x20, 0x15, 0x6E};

} // namespace engine::gfxengine::constants

#endif
