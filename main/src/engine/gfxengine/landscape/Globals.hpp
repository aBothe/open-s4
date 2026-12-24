/*
 * Globals.hpp - GfxEngine globals shared by the landscape draw files, named from their use.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_GLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_GLOBALS_HPP

#include "msvc6.h"

namespace engine::gfxengine::landscape {

inline uint32_t &VertexEnd() { return GAME_VAR(uint32_t, 0x18CA11D8); }  /* the end of the vertex batch (the next vertex to write) */
inline int32_t &VertexEndSigned() { return GAME_VAR(int32_t, 0x18CA11D8); }  /* the same dword, where the original computes with it signed */
inline int32_t &ViewOriginX() { return GAME_VAR(int32_t, 0x18C38FF0); }  /* added to the x of every batched vertex */
inline int32_t &ViewOriginY() { return GAME_VAR(int32_t, 0x18C38FF4); }  /* added to the y of every batched vertex */
inline uint8_t &DrawOk() { return GAME_VAR(uint8_t, 0x18C3A504); }  /* cleared after a failed DrawPrimitive */
inline uint8_t &OddColumn() { return GAME_VAR(uint8_t, 0x18CA11F1); }  /* the column parity flag of the current column */
inline uint8_t &UvWrapped() { return GAME_VAR(uint8_t, 0x18CA11F2); }  /* set when a u coordinate passed the texture edge */
inline uint8_t &VerticesNeedOrigin() { return GAME_VAR(uint8_t, 0x18CA11FC); }  /* the batch still needs ViewOriginX/Y added */
inline int32_t &TextureSlot() { return GAME_VAR(int32_t, 0x18CA11CC); }  /* the texture slot of the batch */
inline int32_t &TextureSlotBias() { return GAME_VAR(int32_t, 0x18CA11D4); }  /* added to the slot table byte */
inline uint32_t &TexturePixels() { return GAME_VAR(uint32_t, 0x18CA11E0); }  /* the texel base of the software triangle routine */
inline int32_t &MapStride() { return GAME_VAR(int32_t, 0x18CA07F8); }  /* the map size in cells (LayerMapSize, copied by the prologue) */
inline uint8_t &TextureFlagByte() { return GAME_VAR(uint8_t, 0x18CA11F0); }  /* the flag byte of the texture select (GUESS: name from its uses) */
inline int32_t &CornerPhase() { return GAME_VAR(int32_t, 0x18CA11F8); }  /* set to ebp or 0xF by the column code, read as the corner index (GUESS) */
inline uint32_t &TemplateWord() { return GAME_VAR(uint32_t, 0x18CA155C); }  /* a dword of the vertex templates (GUESS: name from its uses) */
inline float &ColumnTempA() { return GAME_VAR(float, 0x18C76784); }  /* a float temporary of the column code (GUESS) */
inline float &ColumnTempB() { return GAME_VAR(float, 0x18C76788); }  /* the float temporary of the column code (GUESS) */
inline float &ColumnThreshold() { return GAME_VAR(float, 0x18C33978); }  /* the column threshold (GUESS: a constant read by BeginColumn) */
inline float &ColumnBase() { return GAME_VAR(float, 0x18C33970); }  /* the column base constant (GUESS) */
inline float &ColumnStep() { return GAME_VAR(float, 0x18C3396C); }  /* the column step constant (GUESS) */
inline float &ColumnScale() { return GAME_VAR(float, 0x18C3397C); }  /* the column scale constant (GUESS) */
inline float &ColumnOffset() { return GAME_VAR(float, 0x18C3A514); }  /* the column offset, a float (0x3B000000 and 0x3B800000 are its bit patterns) */
inline int32_t &ColumnCount() { return GAME_VAR(int32_t, 0x18C3A510); }  /* the last column index plus one (GUESS) */

} // namespace engine::gfxengine::landscape

#endif
