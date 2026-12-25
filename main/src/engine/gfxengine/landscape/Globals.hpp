/*
 * Globals.hpp - GfxEngine globals shared by the landscape draw files, named from their use.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_GLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_GLOBALS_HPP

#include "engine/gfxengine/landscape/TextureTables.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "msvc6.h"

namespace engine::gfxengine::landscape {

inline uint32_t &VertexEnd() { return GAME_VAR(uint32_t, 0x18CA11D8); }  /* the end of the vertex batch (the next vertex to write) */
inline int32_t &VertexEndSigned() { return GAME_VAR(int32_t, 0x18CA11D8); }  /* the same dword, where the original computes with it signed */
inline uint8_t &DrawOk() { return GAME_VAR(uint8_t, 0x18C3A504); }  /* cleared after a failed DrawPrimitive */
inline uint8_t &OddColumn() { return GAME_VAR(uint8_t, 0x18CA11F1); }  /* the column parity flag of the current column */
inline uint8_t &UvWrapped() { return GAME_VAR(uint8_t, 0x18CA11F2); }  /* set when a u coordinate passed the texture edge */
inline uint8_t &VerticesNeedOrigin() { return GAME_VAR(uint8_t, 0x18CA11FC); }  /* the batch still needs GfxViewState::OriginX/Y added */
inline int32_t &TextureSlot() { return GAME_VAR(int32_t, 0x18CA11CC); }  /* the texture slot of the batch */
inline int32_t &TextureSlotBias() { return GAME_VAR(int32_t, 0x18CA11D4); }  /* added to the slot table byte */
inline uint32_t &TexturePixels() { return GAME_VAR(uint32_t, 0x18CA11E0); }  /* the texel base of the software triangle routine */
inline int32_t &MapStride() { return GAME_VAR(int32_t, 0x18CA07F8); }  /* the map size in cells (LayerMapSize, copied by the prologue) */
inline uint8_t &TextureFlagByte() { return GAME_VAR(uint8_t, 0x18CA11F0); }  /* the flag byte of the texture select (GUESS: name from its uses) */
inline int32_t &CornerPhase() { return GAME_VAR(int32_t, 0x18CA11F8); }  /* set to ebp or 0xF by the column code, read as the corner index (GUESS) */
inline uint32_t &TemplateWord() { return GAME_VAR(uint32_t, 0x18CA155C); }  /* a dword of the vertex templates (GUESS: name from its uses) */
inline int32_t &TemplateWordSigned() { return GAME_VAR(int32_t, 0x18CA155C); }  /* TemplateWord, read signed (the software triangle shifts it) */
inline float &ColumnTempA() { return GAME_VAR(float, 0x18C76784); }  /* a float temporary of the column code (GUESS) */
inline float &ColumnTempB() { return GAME_VAR(float, 0x18C76788); }  /* the float temporary of the column code (GUESS) */
inline const float &ColumnThreshold() { return constants::kColumnThreshold; }  /* the column threshold (GUESS: a constant read by BeginColumn) */
inline const float &ColumnBase() { return constants::kColumnBase; }  /* the column base constant (GUESS) */
inline const float &ColumnStep() { return constants::kColumnStep; }  /* the column step constant (GUESS) */
inline const float &ColumnScale() { return constants::kColumnScale; }  /* the column scale constant (GUESS) */
inline float &ColumnOffset() { return GAME_VAR(float, 0x18C3A514); }  /* the column offset, a float (0x3B000000 and 0x3B800000 are its bit patterns) */
inline int32_t &ColumnCount() { return GAME_VAR(int32_t, 0x18C3A510); }  /* the last column index plus one (GUESS) */
/* the same dwords read as integers where the original moves and compares them as raw dwords (see the float accessors above) */
inline uint32_t ColumnBaseBits() { return __builtin_bit_cast(uint32_t, constants::kColumnBase); }  /* ColumnBase, as its raw dword */
inline int32_t ColumnBaseSigned() { return __builtin_bit_cast(int32_t, constants::kColumnBase); }  /* ColumnBase, read signed */
inline uint32_t ColumnThresholdBits() { return __builtin_bit_cast(uint32_t, constants::kColumnThreshold); }  /* ColumnThreshold, as its raw dword */
inline int32_t ColumnThresholdSigned() { return __builtin_bit_cast(int32_t, constants::kColumnThreshold); }  /* ColumnThreshold, read signed */
inline uint32_t &ColumnOffsetBits() { return GAME_VAR(uint32_t, 0x18C3A514); }  /* ColumnOffset, as its raw dword (0x3B000000 / 0x3B800000 are stored here) */
inline const float &ColumnFactor() { return constants::kColumnFactor; }  /* a float factor of the column code (GUESS) */
inline uint32_t &TextureSlotBits() { return GAME_VAR(uint32_t, 0x18CA11CC); }  /* TextureSlot, as its raw dword */
inline uint32_t &TextureSlotBiasBits() { return GAME_VAR(uint32_t, 0x18CA11D4); }  /* TextureSlotBias, as its raw dword */
inline uint32_t &MapStrideBits() { return GAME_VAR(uint32_t, 0x18CA07F8); }  /* MapStride, as its raw dword */
inline uint32_t &SoftwarePoolCursor() { return GAME_VAR(uint32_t, 0x18CA1200); }  /* the next free slot of the software triangle pool (GUESS) */
inline uint32_t &AttrA() { return GAME_VAR(uint32_t, 0x18CA1590); }  /* a vertex attribute written from Attr(0x18) (GUESS) */
inline int16_t &AttrAHalf() { return GAME_VAR(int16_t, 0x18CA1590); }  /* the low half of AttrA, read signed (GUESS) */
inline uint32_t &AttrB() { return GAME_VAR(uint32_t, 0x18CA1594); }  /* a vertex attribute written from Attr(0x1C) (GUESS) */
inline int16_t &AttrBHalf() { return GAME_VAR(int16_t, 0x18CA1594); }  /* the low half of AttrB, read signed (GUESS) */
inline int32_t &SampleA() { return GAME_VAR(int32_t, 0x18C76B9C); }  /* a corner sample word read by BeginCell (GUESS) */
inline uint32_t &SampleAUnsigned() { return GAME_VAR(uint32_t, 0x18C76B9C); }  /* SampleA, read unsigned by CornerSample (GUESS) */
inline int32_t &SampleB() { return GAME_VAR(int32_t, 0x18C76BDC); }  /* a corner sample word read by BeginCell (GUESS) */
inline uint32_t &SampleBUnsigned() { return GAME_VAR(uint32_t, 0x18C76BDC); }  /* SampleB, read unsigned by CornerSample (GUESS) */

/* the view state of the landscape draw: the origin and the fractions of the last full redraw (Saved*), the dirty origins
 * of the column and the row (DirtyColumnOrigin, DirtyRowOrigin), and the view of the previous frame (Previous*). The
 * names are GUESSES from their uses in Draw.cpp; the addresses are the original's */
inline int32_t &SavedScrollX() { return GAME_VAR(int32_t, 0x18CA07EC); }
inline int32_t &SavedScrollY() { return GAME_VAR(int32_t, 0x18CA08C4); }
inline int32_t &SavedFracX() { return GAME_VAR(int32_t, 0x18C76B90); }
inline int32_t &SavedFracY() { return GAME_VAR(int32_t, 0x18C7678C); }
inline int32_t &DirtyColumnOrigin() { return GAME_VAR(int32_t, 0x18CA08C0); }
inline int32_t &DirtyRowOrigin() { return GAME_VAR(int32_t, 0x18CA07FC); }
inline int32_t &PreviousScrollY() { return GAME_VAR(int32_t, 0x18C7677C); }
inline int32_t &PreviousScrollX() { return GAME_VAR(int32_t, 0x18C76780); }
inline int32_t &PreviousFracX() { return GAME_VAR(int32_t, 0x18CA11C8); }
inline int32_t &PreviousFracY() { return GAME_VAR(int32_t, 0x18C983E0); }

/* the byte tables of the landscape, indexed by the offset the caller computes (the names come from their uses) */
inline const uint8_t &DrawnKindByte(uint32_t i) { return tables::kDrawnKind[i]; }   /* 0x18C33A8C: the drawn kind of a cell kind */
inline const uint8_t &TextureKindByte(uint32_t i) { return tables::kTextureKind[i]; } /* 0x18C33868: the entry pair index of a drawn kind */
inline const uint8_t &TextureSelectByte(uint32_t i) { return tables::kTextureSelect[i]; } /* 0x18C3398C: the texture select per index */
/* 0x18CA0804 + 4 * slot: the texel base of each texture slot (TexturePixels is the one the draw uses) */
inline uint32_t &TexturePixelTable(uint32_t slot) { return GAME_VAR(uint32_t, 0x18CA0804u + slot * 4u); }
/* the 8-byte colour entries (offset = index * 8): the diffuse and the specular dword of a shade and light entry */
inline uint32_t &ColourDiffuse(uint32_t offset) { return GAME_VAR(uint32_t, 0x18C783DCu + offset); }
inline uint32_t &ColourSpecular(uint32_t offset) { return GAME_VAR(uint32_t, 0x18C783E0u + offset); }

} // namespace engine::gfxengine::landscape

#endif
