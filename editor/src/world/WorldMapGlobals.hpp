/* WorldMapGlobals.hpp - the globals and engine imports of S4Editor.exe that the map functions of src\world\ use. The grids
 * and objects stay in the exe while original code uses them (Original.hpp). Names are guesses from their use. */
#ifndef S4E_WORLD_WORLDMAPGLOBALS_HPP
#define S4E_WORLD_WORLDMAPGLOBALS_HPP

#include <stdint.h>

#include "Original.hpp"
#include "msvc6.h"
#include "objects/ObjectEntryLog.hpp"
#include "objects/ObjectRecordList.hpp"
#include "tools/ToolEntryList6.hpp"
#include "tools/ToolEntryList8.hpp"
#include "world/GroundCell.hpp"
#include "world/MapCellInfo.hpp"
#include "world/MapGeneralInformation.hpp"

namespace editor {
namespace world {

/* the grids, width * width cells each */
inline MapCellInfo *&CellInformation() { return OriginalGlobal<MapCellInfo *>(0x48DB1C); }
inline GroundCell *&Ground() { return OriginalGlobal<GroundCell *>(0x48DB18); }
inline uint8_t *&CellFlags() { return OriginalGlobal<uint8_t *>(0x48DB20); }   /* a byte per cell */
inline uint16_t *&MinimapGrid() { return OriginalGlobal<uint16_t *>(0x48DB24); } /* a word per cell (allocated 4 bytes each) */
inline uint16_t *&CellWords() { return OriginalGlobal<uint16_t *>(0x48DB28); }   /* a word per cell (allocated 4 bytes each) */
inline uint8_t *&SmoothingMarks() { return OriginalGlobal<uint8_t *>(0x48DB2C); } /* a byte per cell */

/* the objects of the map */
inline tools::ToolEntryList8 *&MapObjectList() { return OriginalGlobal<tools::ToolEntryList8 *>(0x48DAF4); } /* guess: map objects */
inline tools::ToolEntryList6 *&SettlerList() { return OriginalGlobal<tools::ToolEntryList6 *>(0x48DAF8); }
inline tools::ToolEntryList8 *&StackList() { return OriginalGlobal<tools::ToolEntryList8 *>(0x48DAFC); } /* derived, vtable 0x445BF4 */
inline objects::ObjectRecordList *&BuildingList() { return OriginalGlobal<objects::ObjectRecordList *>(0x48DB00); }
inline objects::ObjectEntryLog *&UndoLog() { return OriginalGlobal<objects::ObjectEntryLog *>(0x48DB0C); }

/* the objects of tools::MapData (0x48DB04: 0x51B98 bytes; 0x48DB08: 0x494 bytes) */
inline const uint8_t *MapDataBytes() { return OriginalGlobal<const uint8_t *>(0x48DB04); }
inline const uint8_t *ObjectCatalogBytes() { return OriginalGlobal<const uint8_t *>(0x48DB08); }

inline MapGeneralInformation &GeneralInformation() { return OriginalGlobal<MapGeneralInformation>(0x457188); }

/* IGfxEngine (GfxEngine.dll): the editor's engine object and the import slots. All stdcall with the engine first. */
inline void *Engine() { return OriginalGlobal<void *>(0x46CE60); }

using SetObjectLayerAccessFunction = void(CC_STDCALL *)(void *engine, uintptr_t callback, uint16_t *cellWords,
                                                        uint16_t *minimapWords);
using SetCallbackFunction = void(CC_STDCALL *)(void *engine, uintptr_t callback);
using SetGfxLayerAccessFunction = void(CC_STDCALL *)(void *engine, int32_t width, GroundCell *ground);
using SetValueFunction = void(CC_STDCALL *)(void *engine, int32_t value);

inline SetObjectLayerAccessFunction SetObjectLayerAccess() { return OriginalGlobal<SetObjectLayerAccessFunction>(0x4450AC); }
inline SetCallbackFunction SetOwnerIDCallback() { return OriginalGlobal<SetCallbackFunction>(0x4450B0); }
inline SetGfxLayerAccessFunction SetGfxLayerAccess() { return OriginalGlobal<SetGfxLayerAccessFunction>(0x4450A4); }
inline SetCallbackFunction SetMiniMapColorCallback() { return OriginalGlobal<SetCallbackFunction>(0x4450A8); }
inline SetValueFunction SetCameraMode() { return OriginalGlobal<SetValueFunction>(0x4450D8); }
inline SetCallbackFunction SetReloadCallback() { return OriginalGlobal<SetCallbackFunction>(0x445100); }
inline SetValueFunction UpdateWorldPosition() { return OriginalGlobal<SetValueFunction>(0x445074); }

} // namespace world
} // namespace editor

#endif
