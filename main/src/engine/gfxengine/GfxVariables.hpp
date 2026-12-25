/*
 * GfxVariables.hpp - the variables of GfxEngine.dll that the rebuild owns now. Each block keeps the layout of the
 * original: several names index the same memory. The comments give the original address of the block.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXVARIABLES_HPP
#define S4R_ENGINE_GFXENGINE_GFXVARIABLES_HPP

#include <stdint.h>

/* the 32-bit address of a block, where the code computes with addresses */
#define GFX_ADDR(block) static_cast<uint32_t>(reinterpret_cast<uintptr_t>(block))

extern "C" {

extern uint32_t S4R_cursorKeys[0x8];   /* 0x18C38FA8: the cursor state and the colour keys */
extern uint32_t S4R_renderConfig[0xA];   /* 0x18C38FC8: the SGfxRenderConfiguration, with the surface size at +0x10 */
extern uint32_t S4R_viewState[0x2A];   /* 0x18C38FF0: view origin, sizes, scroll positions, scales, flags and the delta rows */
extern uint32_t S4R_scaleCopy[0x1];   /* 0x18C407A0: the copy of the triangle scale */
extern uint32_t S4R_surfaceDescs[0x3A];   /* 0x18C407A8: the static surface description pair */
extern uint32_t S4R_staticFill[0x19];   /* 0x18C40890: a DDBLTFX */
extern uint32_t S4R_pair408F4[0x3];   /* 0x18C408F4: a position pair */
extern uint32_t S4R_videoConfig[0xA];   /* 0x18C40900: the render configuration of the video mode */
extern uint32_t S4R_textParameters[0x4];   /* 0x18C40928: colour, font height and position of the temporary text */
extern uint32_t S4R_guiFill[0x5B];   /* 0x18C65D60: GUI DDBLTFXs, their guards, the cursors and a word */
extern uint32_t S4R_objectRecords[0x1B5];   /* 0x18C65ECC: the object draw records, their source rows, the present DDBLTFX, the current device, the index waves */
extern uint32_t S4R_cursorSettings[0xA];   /* 0x18C665A0: borderstone, cursor and callback words */
extern uint32_t S4R_terrainColours[0x140];   /* 0x18C665C8: TerrainColourTable */
extern uint32_t S4R_scaled6D14C[0x1];   /* 0x18C6D14C: a scaled constant */
extern uint32_t S4R_miniMapColorProc[0x1];   /* 0x18C737DC: the mini map colour callback */
extern uint32_t S4R_playerColours[0x9B];   /* 0x18C737E0: the player shade table, the owner colours and the player colour table */
extern uint32_t S4R_objectListC[0x1F9];   /* 0x18C73A4C: 20 byte records */
extern uint32_t S4R_objectCounts[0x3];   /* 0x18C74230: object surface bits, a list count and a shade factor */
extern uint32_t S4R_cameraLift[0x200];   /* 0x18C7423C: HeightLiftTable::Camera */
extern uint32_t S4R_factor565[0x1];   /* 0x18C74A3C: a shade factor */
extern uint32_t S4R_rowScratch[0x80];   /* 0x18C74A40: the row and palette copies of the object draws */
extern uint32_t S4R_drawScratch[0x7];   /* 0x18C74C40: resource pitch, the rectangle bounds and a shade source */
extern uint32_t S4R_mainLift[0x200];   /* 0x18C74C5C: HeightLiftTable::Main */
extern uint32_t S4R_scaled7545C[0x1];   /* 0x18C7545C: a scaled constant */
extern uint32_t S4R_objectListA[0x12F];   /* 0x18C75460: 12 byte records */
extern uint32_t S4R_shadeOut[0x80];   /* 0x18C7591C: the shaded palette */
extern uint32_t S4R_resourceBits[0x1];   /* 0x18C75B1C: the resource surface bits */
extern uint32_t S4R_objectListB[0x1F9];   /* 0x18C75B20: 20 byte records */
extern uint32_t S4R_drawState[0x6];   /* 0x18C76304: row bytes, list counts, pitch, a shade target and the step pointer */
extern uint32_t S4R_accessoryIcons[0x100];   /* 0x18C7631C: 256 pointers */
extern uint32_t S4R_surfaceState[0x8];   /* 0x18C7671C: the draw surface: pitch, limits, origin and the size table pointer */
extern uint32_t S4R_engineCallbacks[0xF];   /* 0x18C7673C: the object draw routines, callbacks and lock flags */
extern uint32_t S4R_previousScroll[0x6];   /* 0x18C76778: the previous scroll position and column temporaries */
extern uint32_t S4R_rowMaxHeights[0x100];   /* 0x18C76790: RowMaxHeights */
extern uint32_t S4R_savedFracX[0x2];   /* 0x18C76B90: the saved scroll fraction */
extern uint32_t S4R_landscapeColours[0x8611];   /* 0x18C76B98: the colour ramps, the tile transitions and the shade table: one object */
extern uint32_t S4R_previousFraction[0x2];   /* 0x18C983DC: the previous scroll fraction */
extern uint32_t S4R_texturePalettes[0x2100];   /* 0x18C983E4: 44 palettes of 0x300 bytes */
extern uint32_t S4R_scrollState[0x8];   /* 0x18CA07E4: saved and previous scroll values, the map stride */
extern uint32_t S4R_texturePages[0x2C];   /* 0x18CA0804: 44 texture pointers */
extern uint32_t S4R_cameraState[0x5];   /* 0x18CA08B4: camera sums and origins */
extern uint32_t S4R_vertexTemplates[0x240];   /* 0x18CA08C8: the texture templates */
extern uint32_t S4R_landscapeState[0xE];   /* 0x18CA11C8: the landscape draw variables */

} /* extern "C" */

#endif
