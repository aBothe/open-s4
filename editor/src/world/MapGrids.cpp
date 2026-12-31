/* MapGrids.cpp - 0x41B790 and 0x41BAA0 (see MapGrids.hpp). */
#include "tools/ToolStackList.hpp"
#include "objects/ObjectRecordListRelease.hpp"
#include "editing/EditingRecordDefaults.hpp"
#include "world/MapGrids.hpp"

#include "Original.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "startup/StartupGfxOptions.hpp"
#include "tools/ToolCellFunctions.hpp"
#include "tools/ToolGlobals.hpp"
#include "world/ObjectInfoCallback.hpp"
#include "world/WorldConstants.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace world {

namespace {

/* the callbacks given to the engine: the ported functions, with the signatures and conventions of the original's
 * addresses (0x41B470 fastcall, 0x41B460 fastcall, 0x411A40 fastcall, 0x404F10 stdcall; see their headers) */
uintptr_t ObjectInfoCallbackAddress() { return reinterpret_cast<uintptr_t>(&S4R_ObjectInfoOfId); }
uintptr_t OwnerIdCallbackAddress() { return reinterpret_cast<uintptr_t>(&S4R_ByteTableEntry); }
uintptr_t MiniMapColorCallbackAddress() { return reinterpret_cast<uintptr_t>(&tools::S4R_ToolTripleForCellWord); }
::editor::imports::gfxengine::ReloadCallbackFunction ReloadCallbackAddress()
{
    return reinterpret_cast<::editor::imports::gfxengine::ReloadCallbackFunction>(&startup::S4R_ApplyStartupGfxOptions);
}

constexpr uint32_t kUndoLogCapacity = 0x86470;


template <class Type> Type *AllocateBlock(uint32_t byteCount) {
    return static_cast<Type *>(tools::AllocateEntryBytes(byteCount));
}

template <class Type> void Free(Type *&pointer) {
    if (pointer != nullptr) {
        tools::FreeEntryBytes(pointer);
        pointer = nullptr;
    }
}

} // namespace

int32_t CC_CDECL MapGrids::Allocate(int32_t width) {
    uint32_t cellCount = static_cast<uint32_t>(width) * static_cast<uint32_t>(width);
    tools::MapWidthGlobal() = width;
    tools::MapCellCountGlobal() = cellCount;
    CellInformation() = AllocateBlock<MapCellInfo>(cellCount * 4);
    Ground() = AllocateBlock<GroundCell>(cellCount * 4);
    CellFlags() = AllocateBlock<uint8_t>(cellCount);
    MinimapGrid() = AllocateBlock<uint16_t>(cellCount * 4);
    CellWords() = AllocateBlock<uint16_t>(cellCount * 4);
    SmoothingMarks() = AllocateBlock<uint8_t>(cellCount);

    tools::ToolEntryList8 *mapObjects = AllocateBlock<tools::ToolEntryList8>(0x10);
    MapObjectList() = mapObjects != nullptr ? tools::S4R_ToolEntryList8_Construct(mapObjects) : nullptr;
    tools::ToolEntryList6 *settlers = AllocateBlock<tools::ToolEntryList6>(0x14);
    SettlerList() = settlers != nullptr ? tools::S4R_ToolEntryList6_Construct(settlers) : nullptr;
    objects::ObjectRecordList *buildings = AllocateBlock<objects::ObjectRecordList>(0x1848);
    BuildingList() = buildings != nullptr ? buildings->Construct(static_cast<uint32_t>(width)) : nullptr;
    void *stacks = tools::AllocateEntryBytes(0x14);
    if (stacks != nullptr)
        stacks = tools::S4R_ToolStackList_Construct(static_cast<tools::ToolStackList *>(stacks));
    StackList() = static_cast<tools::ToolEntryList8 *>(stacks);
    objects::ObjectEntryLog *log = AllocateBlock<objects::ObjectEntryLog>(0x2C);
    UndoLog() = log != nullptr ? log->Initialize(static_cast<uint32_t>(width), kUndoLogCapacity) : nullptr;

    if (CellInformation() == nullptr || CellFlags() == nullptr || SmoothingMarks() == nullptr ||
        MapObjectList() == nullptr || BuildingList() == nullptr || UndoLog() == nullptr || SettlerList() == nullptr ||
        StackList() == nullptr || Ground() == nullptr || MinimapGrid() == nullptr || CellWords() == nullptr) {
        /* the original keeps what it did allocate */
        tools::MapWidthGlobal() = 0;
        GeneralInformation().width = 0;
        tools::MapCellCountGlobal() = 0;
        return 0;
    }

    SetGfxLayerAccess()(Engine(), width, Ground());
    SetMiniMapColorCallback()(Engine(), MiniMapColorCallbackAddress());
    SetCameraMode()(Engine(), 1);
    GeneralInformation() = MapGeneralInformation{1, 8, 2, 0, 0, 0};
    GeneralInformation().width = static_cast<uint32_t>(width);
    /* 0x42B3C0 sets the six texts of the map (guess) */
    editing::S4R_InitRecordDefaults(reinterpret_cast<uint8_t *>(OriginalAddress(uintptr_t(0x485258))), reinterpret_cast<uint8_t *>(OriginalAddress(uintptr_t(0x4879E8))),
                                    reinterpret_cast<uint8_t *>(OriginalAddress(uintptr_t(0x4899F4))), reinterpret_cast<uint8_t *>(OriginalAddress(uintptr_t(0x4859E4))),
                                    reinterpret_cast<uint8_t *>(OriginalAddress(uintptr_t(0x48B9F4))), reinterpret_cast<uint8_t *>(OriginalAddress(uintptr_t(0x47512C))));
    Fixup(tools::MapWidthGlobal(), 0xB);
    SetObjectLayerAccess()(Engine(), ObjectInfoCallbackAddress(), CellWords(), MinimapGrid());
    SetReloadCallback()(Engine(), ReloadCallbackAddress());
    SetOwnerIDCallback()(Engine(), OwnerIdCallbackAddress());
    SetGfxLayerAccess()(Engine(), width, Ground());
    mapsupport::RandomMapSetup::StampSlotsIntoMinimap();
    return 1;
}

int32_t CC_CDECL MapGrids::Release() {
    OriginalGlobal<uint8_t>(0x48DB14) = 0;
    SetObjectLayerAccess()(Engine(), 0, nullptr, nullptr);
    SetOwnerIDCallback()(Engine(), 0);
    SetGfxLayerAccess()(Engine(), 0, nullptr);
    SetMiniMapColorCallback()(Engine(), 0);
    Free(CellInformation());
    Free(CellFlags());
    Free(Ground());
    Free(SmoothingMarks());
    if (MapObjectList() != nullptr) {
        Free(MapObjectList());
    }
    if (SettlerList() != nullptr) {
        SettlerList()->Release();
        Free(SettlerList());
    }
    if (BuildingList() != nullptr) {
        objects::S4R_ObjectRecordList_ReleaseRecords(BuildingList()); /* the destructor body of the record list (guess) */
        Free(BuildingList());
    }
    if (StackList() != nullptr) {
        StackList()->ReleaseDerived();
        Free(StackList());
    }
    if (UndoLog() != nullptr) {
        UndoLog()->ReleaseEntries();
        Free(UndoLog());
    }
    Free(MinimapGrid());
    Free(CellWords());
    return 0;
}

} // namespace world
} // namespace editor
