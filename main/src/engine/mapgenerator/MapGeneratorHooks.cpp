/*
 * MapGeneratorHooks.cpp - installs the rebuilt functions of MapGenerator.dll (engine::mapgenerator, image base 0x1A800000).
 * kHooks: {original entry, its first 5 bytes, the replacement, the S4REBUILD_SKIP tag}. The generator must give byte
 * identical maps: compare with S4REBUILD_TRACEMAPGEN and S4REBUILD_MAPGENSEED (CRandomMaps.cpp).
 */
#include "msvc6.h"
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/mapgenerator/CellField.hpp"
#include "engine/mapgenerator/GenerateState.hpp"
#include "engine/mapgenerator/IMapGeneratorHost.hpp"
#include "engine/mapgenerator/MapGenAllocator.hpp"
#include "engine/mapgenerator/MapGenCellMap.hpp"
#include "engine/mapgenerator/MapGenContourGrid.hpp"
#include "engine/mapgenerator/MapGenDiamond.hpp"
#include "engine/mapgenerator/MapGenDiamondB.hpp"
#include "engine/mapgenerator/MapGenDiamondC.hpp"
#include "engine/mapgenerator/MapGenDiamondD.hpp"
#include "engine/mapgenerator/MapGenDiamondE.hpp"
#include "engine/mapgenerator/MapGenDiamondF.hpp"
#include "engine/mapgenerator/MapGenGrid.hpp"
#include "engine/mapgenerator/MapGenLcg.hpp"
#include "engine/mapgenerator/MapGenPath.hpp"
#include "engine/mapgenerator/MapGenPointList.hpp"
#include "engine/mapgenerator/MapGenPointTriple.hpp"
#include "engine/mapgenerator/MapGenRandomSource.hpp"
#include "engine/mapgenerator/MapGenRecord.hpp"
#include "engine/mapgenerator/MapGenScanState.hpp"
#include "engine/mapgenerator/MapGenWalkField.hpp"
#include "engine/mapgenerator/RandomMapParams.hpp"
#include "engine/mapgenerator/RebuiltMapGenerator.hpp"
#include "engine/mapgenerator/TerrainPasses.hpp"
#include "engine/mapgenerator/WordGrid.hpp"

namespace engine {
namespace mapgenerator {

namespace {

const DllHook kHooks[] = {
    {0x1A801000, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)MapGenHook_CellField_Construct, "MapGenerator::CellField::Construct"},
    {0x1A801030, {0x83, 0xEC, 0x54, 0x53, 0x8B}, (void *)MapGenHook_CellField_PlacePoints, "MapGenerator::CellField::PlacePoints"},
    {0x1A8017E0, {0x83, 0xEC, 0x30, 0x53, 0x55}, (void *)MapGenHook_MapGenDiamond_DrawEdges, "MapGenerator::MapGenDiamond::DrawEdges"},
    {0x1A801A40, {0x81, 0xEC, 0x14, 0x08, 0x00}, (void *)MapGenHook_MapGenDiamond_Flood, "MapGenerator::MapGenDiamond::Flood"},
    {0x1A801C60, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)MapGenHook_MapGenDiamond_MarkCell, "MapGenerator::MapGenDiamond::MarkCell"},
    {0x1A801C90, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)MapGenHook_WordGrid_Construct, "MapGenerator::WordGrid::Construct"},
    {0x1A801CC0, {0x8B, 0x01, 0x50, 0xE8, 0x18}, (void *)MapGenHook_WordGrid_Free, "MapGenerator::WordGrid::Free"},
    {0x1A801CD0, {0x8B, 0x41, 0x04, 0x56, 0x8B}, (void *)MapGenHook_WordGrid_Get, "MapGenerator::WordGrid::Get"},
    {0x1A801D10, {0x8B, 0x41, 0x04, 0x56, 0x8B}, (void *)MapGenHook_WordGrid_Set, "MapGenerator::WordGrid::Set"},
    {0x1A801D70, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)MapGenHook_MapGenScanState_Construct, "MapGenerator::MapGenScanState::Construct"},
    {0x1A801DC0, {0x83, 0xEC, 0x20, 0xA1, 0x6C}, (void *)MapGenHook_MapGenContourGrid_Trace, "MapGenerator::MapGenContourGrid::Trace"},
    {0x1A8027D0, {0x81, 0xEC, 0x20, 0x04, 0x00}, (void *)MapGenHook_MapGenGrid_FloodFindNearest, "MapGenerator::MapGenGrid::FloodFindNearest"},
    {0x1A802A80, {0x8B, 0x01, 0x50, 0xE8, 0x58}, (void *)MapGenHook_MapGenGrid_Release, "MapGenerator::MapGenGrid::Release"},
    {0x1A802A90, {0x8B, 0x41, 0x04, 0x56, 0x8B}, (void *)MapGenHook_MapGenGrid_CellAt, "MapGenerator::MapGenGrid::CellAt"},
    {0x1A802AF0, {0x8B, 0x41, 0x04, 0x8B, 0xD0}, (void *)MapGenHook_MapGenGrid_RawAt, "MapGenerator::MapGenGrid::RawAt"},
    {0x1A802BB0, {0x83, 0xEC, 0x20, 0x53, 0x55}, (void *)MapGenHook_MapGenDiamondB_Trace, "MapGenerator::MapGenDiamondB::Trace"},
    {0x1A802F60, {0x8B, 0x44, 0x24, 0x24, 0x8B}, (void *)MapGenHook_MapGenDiamondF_Construct, "MapGenerator::MapGenDiamondF::Construct"},
    {0x1A803000, {0x83, 0xEC, 0x08, 0x53, 0x8B}, (void *)MapGenHook_MapGenDiamondF_ShadeCell, "MapGenerator::MapGenDiamondF::ShadeCell"},
    {0x1A803120, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)MapGenHook_MapGenDiamondF_Stamp, "MapGenerator::MapGenDiamondF::Stamp"},
    {0x1A8031A0, {0x6A, 0xFF, 0x68, 0x1C, 0x7F}, (void *)MapGenHook_RebuiltMapGenerator_InitRandomMap, "MapGenerator::RebuiltMapGenerator::InitRandomMap"},
    {0x1A8035C0, {0x6A, 0xFF, 0x68, 0x3E, 0x7F}, (void *)MapGenHook_RebuiltMapGenerator_CreatePreview, "MapGenerator::RebuiltMapGenerator::CreatePreview"},
    {0x1A8042B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)MapGenHook_RebuiltMapGenerator_GenerateRandomMap, "MapGenerator::RebuiltMapGenerator::GenerateRandomMap"},
    {0x1A8059F0, {0x83, 0xEC, 0x08, 0x8B, 0x0D}, (void *)MapGenHook_TerrainPasses_ConvertEdgeKind, "MapGenerator::TerrainPasses::ConvertEdgeKind"},
    {0x1A805AF0, {0xA1, 0x34, 0x90, 0x80, 0x1A}, (void *)MapGenHook_TerrainPasses_ExpandKindRandomly, "MapGenerator::TerrainPasses::ExpandKindRandomly"},
    {0x1A805DB0, {0x56, 0x8B, 0x35, 0x34, 0x90}, (void *)MapGenHook_TerrainPasses_ReplaceKindInside, "MapGenerator::TerrainPasses::ReplaceKindInside"},
    {0x1A805E10, {0x8B, 0x15, 0x34, 0x90, 0x80}, (void *)MapGenHook_TerrainPasses_TransposeGridsAboveDiagonal, "MapGenerator::TerrainPasses::TransposeGridsAboveDiagonal"},
    {0x1A805E70, {0x8B, 0x15, 0x34, 0x90, 0x80}, (void *)MapGenHook_TerrainPasses_MirrorGridsAntiDiagonal, "MapGenerator::TerrainPasses::MirrorGridsAntiDiagonal"},
    {0x1A805EF0, {0x51, 0x56, 0x8B, 0x35, 0x34}, (void *)MapGenHook_TerrainPasses_SmoothHeights, "MapGenerator::TerrainPasses::SmoothHeights"},
    {0x1A806080, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)MapGenHook_MapGenWalkField_Construct, "MapGenerator::MapGenWalkField::Construct"},
    {0x1A8060A0, {0x81, 0xEC, 0xA0, 0x00, 0x00}, (void *)MapGenHook_MapGenWalkField_PlaceMirroredPoints, "MapGenerator::MapGenWalkField::PlaceMirroredPoints"},
    {0x1A8065D0, {0x8B, 0x44, 0x24, 0x1C, 0x8B}, (void *)MapGenHook_MapGenDiamondC_Construct, "MapGenerator::MapGenDiamondC::Construct"},
    {0x1A806610, {0x8B, 0x44, 0x24, 0x08, 0x53}, (void *)MapGenHook_MapGenWalkField_Bump, "MapGenerator::MapGenWalkField::Bump"},
    {0x1A806680, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)MapGenHook_MapGenDiamondC_Settle, "MapGenerator::MapGenDiamondC::Settle"},
    {0x1A8067C0, {0x8B, 0x44, 0x24, 0x2C, 0x8B}, (void *)MapGenHook_MapGenDiamondE_Construct, "MapGenerator::MapGenDiamondE::Construct"},
    {0x1A806820, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)MapGenHook_MapGenDiamondE_Scatter, "MapGenerator::MapGenDiamondE::Scatter"},
    {0x1A8069D0, {0x8A, 0x54, 0x24, 0x08, 0x8B}, (void *)MapGenHook_MapGenRecord_Construct, "MapGenerator::MapGenRecord::Construct"},
    {0x1A806A20, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)MapGenHook_MapGenPointTriple_SetFirst, "MapGenerator::MapGenPointTriple::SetFirst"},
    {0x1A806A30, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)MapGenHook_MapGenPointTriple_GetFirst, "MapGenerator::MapGenPointTriple::GetFirst"},
    {0x1A806A50, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)MapGenHook_MapGenPointTriple_GetSecond, "MapGenerator::MapGenPointTriple::GetSecond"},
    {0x1A806A70, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)MapGenHook_MapGenPointTriple_SetSecond, "MapGenerator::MapGenPointTriple::SetSecond"},
    {0x1A806A90, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)MapGenHook_MapGenPointTriple_SetThird, "MapGenerator::MapGenPointTriple::SetThird"},
    {0x1A806AB0, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)MapGenHook_MapGenPointTriple_GetThird, "MapGenerator::MapGenPointTriple::GetThird"},
    {0x1A806AD0, {0x8B, 0x44, 0x24, 0x20, 0x8B}, (void *)MapGenHook_MapGenDiamondD_Construct, "MapGenerator::MapGenDiamondD::Construct"},
    {0x1A806B60, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)MapGenHook_MapGenDiamondD_PaintCell, "MapGenerator::MapGenDiamondD::PaintCell"},
    {0x1A806BB0, {0x83, 0xEC, 0x08, 0x53, 0x56}, (void *)MapGenHook_MapGenPointList_InitPair, "MapGenerator::MapGenPointList::InitPair"},
    {0x1A806CF0, {0x51, 0x55, 0x56, 0x57, 0x8B}, (void *)MapGenHook_MapGenPointList_InitPath, "MapGenerator::MapGenPointList::InitPath"},
    {0x1A807020, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)MapGenHook_MapGenPointList_ReleaseArrays, "MapGenerator::MapGenPointList::ReleaseArrays"},
    {0x1A807040, {0x56, 0x57, 0x8B, 0xF9, 0x33}, (void *)MapGenHook_MapGenPointList_WalkSegments, "MapGenerator::MapGenPointList::WalkSegments"},
    {0x1A807A30, {0xB8, 0xC0, 0x5D, 0x00, 0x00}, (void *)MapGenHook_MapGenRandomSource_Build, "MapGenerator::MapGenRandomSource::Build"},
    {0x1A807C90, {0x33, 0xC0, 0x89, 0x81, 0x00}, (void *)MapGenHook_MapGenRandomSource_Reset, "MapGenerator::MapGenRandomSource::Reset"},
    {0x1A807CA0, {0x8B, 0x81, 0x04, 0x7D, 0x00}, (void *)MapGenHook_MapGenRandomSource_NextValue, "MapGenerator::MapGenRandomSource::NextValue"},
    {0x1A803180, {0x8B, 0x44, 0x24, 0x04, 0xA3}, (void *)MapGenHook_RebuiltMapGenerator_StoreModuleHandle, "MapGenerator::RebuiltMapGenerator::StoreModuleHandle (0x1A803180)"},
    {0x1A801620, {0x8B, 0xC1, 0xC7, 0x00, 0x78}, reinterpret_cast<void *>(MapGenHook_MapGenDiamond_SetVTableOnly), "MapGenerator::MapGenDiamond::SetVTableOnly (0x1A801620)"},
    {0x1A801630, {0x53, 0x55, 0x56, 0x8B, 0xF1}, reinterpret_cast<void *>(MapGenHook_MapGenDiamond_Construct), "MapGenerator::MapGenDiamond::Construct (0x1A801630)"},
    {0x1A801B90, {0x8B, 0x0D, 0x7C, 0x90, 0x80}, reinterpret_cast<void *>(MapGenHook_MapGenLcg_PickBranch), "MapGenerator::MapGenLcg::PickBranch (0x1A801B90)"},
    {0x1A801D50, {0x8B, 0xD1, 0x57, 0x33, 0xC0}, reinterpret_cast<void *>(MapGenHook_WordGrid_Clear), "MapGenerator::WordGrid::Clear (0x1A801D50)"},
    {0x1A802A40, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(MapGenHook_MapGenGrid_Allocate), "MapGenerator::MapGenGrid::Allocate (0x1A802A40)"},
    {0x1A802AC0, {0x8B, 0x41, 0x04, 0x56, 0x8B}, reinterpret_cast<void *>(MapGenHook_MapGenGrid_SetCell), "MapGenerator::MapGenGrid::SetCell (0x1A802AC0)"},
    {0x1A802B40, {0x8B, 0x44, 0x24, 0x1C, 0x8B}, reinterpret_cast<void *>(MapGenHook_MapGenDiamondB_Construct), "MapGenerator::MapGenDiamondB::Construct (0x1A802B40)"},
    {0x1A802E70, {0x83, 0xEC, 0x08, 0x8B, 0x54}, reinterpret_cast<void *>(MapGenHook_MapGenDiamondB_RelaxCell), "MapGenerator::MapGenDiamondB::RelaxCell (0x1A802E70)"},
    {0x1A806380, {0xA0, 0x54, 0x90, 0x80, 0x1A}, reinterpret_cast<void *>(MapGenHook_CellField_PickPair), "MapGenerator::CellField::PickPair (0x1A806380)"},
    {0x1A807080, {0x83, 0xEC, 0x60, 0x53, 0xB8}, reinterpret_cast<void *>(MapGenHook_MapGenPath_Walk), "MapGenerator::MapGenPath::Walk (0x1A807080)"},
    {0x1A807460, {0xB8, 0x0C, 0x10, 0x00, 0x00}, reinterpret_cast<void *>(MapGenHook_MapGenPointList_FindClearCell), "MapGenerator::MapGenPointList::FindClearCell (0x1A807460)"},
    {0x1A8075D0, {0xE9, 0x0B, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(MapGenHook_MapGenRandomSource_BuildGlobalTable), "MapGenerator::MapGenRandomSource::BuildGlobalTable (0x1A8075D0)"},
    {0x1A8075F0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, reinterpret_cast<void *>(MapGenHook_MapGenPath_CountFreeNeighbours), "MapGenerator::MapGenPath::CountFreeNeighbours (0x1A8075F0)"},
    {0x1A807780, {0x83, 0xEC, 0x0C, 0x53, 0x55}, reinterpret_cast<void *>(MapGenHook_MapGenPath_Trace), "MapGenerator::MapGenPath::Trace (0x1A807780)"},
};

} // namespace

void S4R_InstallMapGeneratorHooks()
{
    InstallDllHooks("MapGenerator.dll", 0x1A800000, kHooks, sizeof(kHooks) / sizeof(kHooks[0]));
}

} /* namespace mapgenerator */
} /* namespace engine */
