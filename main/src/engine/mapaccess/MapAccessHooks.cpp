/*
 * MapAccessHooks.cpp - installs the rebuilt functions of MapAccess.dll (engine::mapaccess). kHooks is the table: each entry is
 * {original entry, its first 5 bytes, the replacement, the S4REBUILD_SKIP tag}. The expected bytes were read with pefile from
 * MapAccess.dll. Each entry was checked against the listing (ret N, stores, order, return values, IAT slots).
 * Also hooked: the CRC (0x19C025C0), the chunk check (0x19C02190) and the catalog's AddRecord, InitSetup and RemoveRecord (0x19C02A00,
 * 0x19C02AA0, 0x19C02AF0), the compressor's and the decoder's C interfaces (0x19C03090, 0x19C030F0) and BuildCodeTable (0x19C048B0).
 * Not hooked: MA_OpenMapFile (0x19C01130, SEH frame, not rebuilt yet). MA_GetPlayerData (0x19C01ED0) and MA_GetMapProperty (0x19C02330)
 * are hooked; their catalog callees (0x19C02BA0 .. 0x19C02D70) are read directly by the port and are not hooked.
 * The static initialiser at 0x19C01000 and the catalog constructor (0x19C028A0 / 0x19C028B0) run before any hook is installed, so
 * they are not hooked.
 */
#include "msvc6.h"
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/mapaccess/MapCatalog.hpp"
#include "engine/mapaccess/RebuiltMapAccess.hpp"
#include "engine/mapaccess/MapAccessHooks.hpp"
#include "engine/mapaccess/MapAccessModel.hpp"
#include "engine/mapaccess/MapAccessCompressor.hpp"
#include "engine/mapaccess/MapAccessPackedEncoder.hpp"
#include "engine/mapaccess/MapAccessPackedDecoder.hpp"
#include "engine/mapaccess/MapAccessCipher.hpp"
#include "io/Cipher.hpp"

/* ---- the thunks: each keeps the calling convention and the ret N of its original entry ---- */
namespace {

using engine::mapaccess::MapCatalog;
using engine::mapaccess::RebuiltMapAccess;

/* 0x19C01120: GetMapAccessInterfaceVersion (stdcall, ret 0) */
int CC_STDCALL MapAccessHook_GetMapAccessInterfaceVersion() { return RebuiltMapAccess::GetMapAccessInterfaceVersion(); }
/* 0x19C01E70: MA_CloseMapFile (stdcall, ret 0) */
void CC_STDCALL MapAccessHook_CloseMapFile() { RebuiltMapAccess::CloseMapFile(); }
/* 0x19C01E80: MA_GetNumberOfPlayers (stdcall, ret 4) */
void CC_STDCALL MapAccessHook_GetNumberOfPlayers(int *out) { RebuiltMapAccess::GetNumberOfPlayers(out); }
/* 0x19C01EA0: MA_GetNumberOfSetups (stdcall, ret 4) */
void CC_STDCALL MapAccessHook_GetNumberOfSetups(int *out) { RebuiltMapAccess::GetNumberOfSetups(out); }
/* 0x19C02090: MA_GetMapData (stdcall, ret 0x14) */
void CC_STDCALL MapAccessHook_GetMapData(int *a, int *b, int *c, int *d, int *e) { RebuiltMapAccess::GetMapData(a, b, c, d, e); }
/* 0x19C02130: MA_GetPreviewMapRawData (stdcall, ret 0xC) */
void CC_STDCALL MapAccessHook_GetPreviewMapRawData(int *width, int *height, VARIANT *image)
{
    RebuiltMapAccess::GetPreviewMapRawData(width, height, image);
}
/* 0x19C02210: MA_IsEditorMap (stdcall, ret 4) */
void CC_STDCALL MapAccessHook_IsEditorMap(int *out) { RebuiltMapAccess::IsEditorMap(out); }
/* 0x19C02220: MA_IsCampaignMap (stdcall, ret 4) */
void CC_STDCALL MapAccessHook_IsCampaignMap(int *out) { RebuiltMapAccess::IsCampaignMap(out); }
/* 0x19C02230: MA_GetDescriptionText (stdcall, ret 8) */
void CC_STDCALL MapAccessHook_GetDescriptionText(int index, uint16_t **out) { RebuiltMapAccess::GetDescriptionText(index, out); }
/* 0x19C022E0: MA_GetDataChecksums (stdcall, ret 8) */
void CC_STDCALL MapAccessHook_GetDataChecksums(int *checksumA, int *checksumB) { RebuiltMapAccess::GetDataChecksums(checksumA, checksumB); }
/* 0x19C01090: ReleaseBuffers (cdecl, ret 0) */
void CC_CDECL MapAccessHook_ReleaseBuffers() { RebuiltMapAccess::ReleaseBuffers(); }
/* 0x19C01020: ResetGlobals (cdecl, ret 0) */
void CC_CDECL MapAccessHook_ResetGlobals() { RebuiltMapAccess::ResetGlobals(); }
/* 0x19C029E0: MapCatalog::GetRecordCount (thiscall, ret 0) */
unsigned CC_THISCALL MapAccessHook_MapCatalog_GetRecordCount(const MapCatalog *self) { return self->GetRecordCount(); }
/* 0x19C029F0: MapCatalog::GetSetupCount (thiscall, ret 0) */
unsigned CC_THISCALL MapAccessHook_MapCatalog_GetSetupCount(const MapCatalog *self) { return self->GetSetupCount(); }
/* 0x19C029E0 .. the catalog helpers below: the same thiscall convention and ret N as their originals */
/* 0x19C02A00: MapCatalog::AddRecord (thiscall, ret 0x10) */
int CC_THISCALL MapAccessHook_MapCatalog_AddRecord(MapCatalog *self, uint32_t a, uint32_t b, uint32_t c, const char *name)
{
    return self->AddRecord(a, b, c, name);
}
/* 0x19C02AA0: MapCatalog::InitSetup (thiscall, ret 0) */
int CC_THISCALL MapAccessHook_MapCatalog_InitSetup(MapCatalog *self) { return self->InitSetup(); }
/* 0x19C02AF0: MapCatalog::RemoveRecord (thiscall, ret 4) */
int CC_THISCALL MapAccessHook_MapCatalog_RemoveRecord(MapCatalog *self, unsigned k) { return self->RemoveRecord(k); }
/* 0x19C02D90: MapCatalog::CopyRecords (thiscall, ret 4) */
unsigned CC_THISCALL MapAccessHook_MapCatalog_CopyRecords(MapCatalog *self, uint8_t *dst) { return self->CopyRecords(dst); }
/* 0x19C02DD0: MapCatalog::ReadRecords (thiscall, eight stack arguments, ret 0x20) */
int CC_THISCALL MapAccessHook_MapCatalog_ReadRecords(MapCatalog *self, void *buffer, void *file, uint32_t unusedFirstArgument,
                                                     unsigned count, int inSize, uint32_t unusedSecondArgument,
                                                     uint32_t unusedThirdArgument, unsigned recordCount)
{
    return self->ReadRecords(buffer, file, unusedFirstArgument, count, inSize, unusedSecondArgument, unusedThirdArgument,
                             recordCount);
}
/* 0x19C023D0: UnpackInPlace (cdecl, ret 0; the result is returned as 0 or 1 in eax) */
int CC_CDECL MapAccessHook_UnpackInPlace(uint8_t *data, int packedSize, int unpackedSize)
{
    return RebuiltMapAccess::UnpackInPlace(data, packedSize, unpackedSize) ? 1 : 0;
}
/* 0x19C02E40: MapCatalog::CopySetup (thiscall, ret 8) */
unsigned CC_THISCALL MapAccessHook_MapCatalog_CopySetup(MapCatalog *self, uint8_t *dst, unsigned s) { return self->CopySetup(dst, s); }
/* 0x19C025C0: Crc16Swapped (cdecl, ret 0) */
uint32_t CC_CDECL MapAccessHook_Crc16Swapped(const uint8_t *data, int length) { return RebuiltMapAccess::Crc16Swapped(data, length); }
/* 0x19C02190: CheckChunkCrc (cdecl, ret 0) */
uint32_t CC_CDECL MapAccessHook_CheckChunkCrc(void *file, int *failed) { return RebuiltMapAccess::CheckChunkCrc(file, failed); }

/* 0x19C01ED0: MA_GetPlayerData (stdcall, ret 0x28) */
void CC_STDCALL MapAccessHook_GetPlayerData(int player, int setup, int *a, int *b, int *c, uint16_t **playerName, uint16_t **setupName,
                                            int *flag1, int *isFull, int *flag2)
{
    RebuiltMapAccess::GetPlayerData(player, setup, a, b, c, playerName, setupName, flag1, isFull, flag2);
}
/* 0x19C02330: MA_GetMapProperty (stdcall, ret 8) */
void CC_STDCALL MapAccessHook_GetMapProperty(int which, int *out) { RebuiltMapAccess::GetMapProperty(which, out); }

} /* namespace */

namespace engine {
namespace mapaccess {

namespace {

/* the hook table; kHooks[] is constant data (no dynamic initialiser) */
const engine::DllHook kHooks[] = {
    {0x19C01120, {0xB8, 0x69, 0x00, 0x00, 0x00}, (void *)MapAccessHook_GetMapAccessInterfaceVersion, "MapAccess::RebuiltMapAccess::GetMapAccessInterfaceVersion"},
    {0x19C01E70, {0xE8, 0x1B, 0xF2, 0xFF, 0xFF}, (void *)MapAccessHook_CloseMapFile, "MapAccess::RebuiltMapAccess::CloseMapFile"},
    {0x19C01E80, {0xA0, 0x88, 0xA0, 0xC0, 0x19}, (void *)MapAccessHook_GetNumberOfPlayers, "MapAccess::RebuiltMapAccess::GetNumberOfPlayers"},
    {0x19C01EA0, {0xA0, 0x88, 0xA0, 0xC0, 0x19}, (void *)MapAccessHook_GetNumberOfSetups, "MapAccess::RebuiltMapAccess::GetNumberOfSetups"},
    {0x19C02090, {0xA0, 0x88, 0xA0, 0xC0, 0x19}, (void *)MapAccessHook_GetMapData, "MapAccess::RebuiltMapAccess::GetMapData"},
    {0x19C02130, {0xA1, 0x8C, 0xA0, 0xC0, 0x19}, (void *)MapAccessHook_GetPreviewMapRawData, "MapAccess::RebuiltMapAccess::GetPreviewMapRawData"},
    {0x19C02210, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)MapAccessHook_IsEditorMap, "MapAccess::RebuiltMapAccess::IsEditorMap"},
    {0x19C02220, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)MapAccessHook_IsCampaignMap, "MapAccess::RebuiltMapAccess::IsCampaignMap"},
    {0x19C022E0, {0xA0, 0x88, 0xA0, 0xC0, 0x19}, (void *)MapAccessHook_GetDataChecksums, "MapAccess::RebuiltMapAccess::GetDataChecksums"},
    {0x19C02230, {0xB8, 0x04, 0x80, 0x00, 0x00}, (void *)MapAccessHook_GetDescriptionText, "MapAccess::RebuiltMapAccess::GetDescriptionText"},
    {0x19C01090, {0xA1, 0x8C, 0xA0, 0xC0, 0x19}, (void *)MapAccessHook_ReleaseBuffers, "MapAccess::RebuiltMapAccess::ReleaseBuffers"},
    {0x19C01020, {0x33, 0xC0, 0xC7, 0x05, 0x30}, (void *)MapAccessHook_ResetGlobals, "MapAccess::RebuiltMapAccess::ResetGlobals"},
    {0x19C029E0, {0x8B, 0x81, 0x54, 0x03, 0x00}, (void *)MapAccessHook_MapCatalog_GetRecordCount, "MapAccess::MapCatalog::GetRecordCount"},
    {0x19C029F0, {0x8B, 0x81, 0x58, 0x03, 0x00}, (void *)MapAccessHook_MapCatalog_GetSetupCount, "MapAccess::MapCatalog::GetSetupCount"},
    {0x19C01ED0, {0xA0, 0x88, 0xA0, 0xC0, 0x19}, (void *)MapAccessHook_GetPlayerData, "MapAccess::RebuiltMapAccess::GetPlayerData"},
    {0x19C02330, {0x8B, 0x44, 0x24, 0x04, 0x48}, (void *)MapAccessHook_GetMapProperty, "MapAccess::RebuiltMapAccess::GetMapProperty"},
    {0x19C02190, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)MapAccessHook_CheckChunkCrc, "MapAccess::RebuiltMapAccess::CheckChunkCrc"},
    {0x19C025C0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)MapAccessHook_Crc16Swapped, "MapAccess::RebuiltMapAccess::Crc16Swapped"},
    {0x19C02A00, {0x8B, 0x81, 0x54, 0x03, 0x00}, (void *)MapAccessHook_MapCatalog_AddRecord, "MapAccess::MapCatalog::AddRecord"},
    {0x19C02AA0, {0x83, 0xB9, 0x58, 0x03, 0x00}, (void *)MapAccessHook_MapCatalog_InitSetup, "MapAccess::MapCatalog::InitSetup"},
    {0x19C02AF0, {0x8B, 0x81, 0x54, 0x03, 0x00}, (void *)MapAccessHook_MapCatalog_RemoveRecord, "MapAccess::MapCatalog::RemoveRecord"},
    {0x19C02D90, {0x53, 0x56, 0x57, 0x8B, 0xD9}, (void *)MapAccessHook_MapCatalog_CopyRecords, "MapAccess::MapCatalog::CopyRecords"},
    {0x19C02E40, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)MapAccessHook_MapCatalog_CopySetup, "MapAccess::MapCatalog::CopySetup"},
    {0x19C02DD0, {0x53, 0x8B, 0x5C, 0x24, 0x14}, (void *)MapAccessHook_MapCatalog_ReadRecords, "MapAccess::MapCatalog::ReadRecords"},
    {0x19C023D0, {0x51, 0x8B, 0x44, 0x24, 0x10}, (void *)MapAccessHook_UnpackInPlace, "MapAccess::UnpackInPlace"},
    {0x19C02CB0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapCatalog_SetRecordB), "MapAccess::MapCatalog::SetRecordB (0x19C02CB0)"},
    {0x19C02CD0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapCatalog_SetRecordC), "MapAccess::MapCatalog::SetRecordC (0x19C02CD0)"},
    {0x19C02CF0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapCatalog_SetRecordA), "MapAccess::MapCatalog::SetRecordA (0x19C02CF0)"},
    {0x19C02EA0, {0x51, 0x53, 0x8B, 0x5C, 0x24}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapCatalog_ReadSetup), "MapAccess::MapCatalog::ReadSetup (0x19C02EA0)"},
    {0x19C03060, {0x6A, 0x18, 0xE8, 0xFF, 0x32}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessCompressor_New), "MapAccess::MapAccessCompressor::New (0x19C03060)"},
    {0x19C03080, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessCompressor_ScratchBufferSize), "MapAccess::MapAccessCompressor::ScratchBufferSize (0x19C03080)"},
    {0x19C030B0, {0x56, 0x8B, 0x74, 0x24, 0x08}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessCompressor_Delete), "MapAccess::MapAccessCompressor::Delete (0x19C030B0)"},
    {0x19C039C0, {0x6A, 0xFF, 0x68, 0xC3, 0x67}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessCompressor_Construct), "MapAccess::MapAccessCompressor::Construct (0x19C039C0)"},
    {0x19C03A50, {0x6A, 0xFF, 0x68, 0xE3, 0x67}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessCompressor_Destruct), "MapAccess::MapAccessCompressor::Destruct (0x19C03A50)"},
    {0x19C03AD0, {0x6A, 0xFF, 0x68, 0xF8, 0x67}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessCompressor_Compress), "MapAccess::MapAccessCompressor::Compress (0x19C03AD0)"},
    {0x19C04690, {0x56, 0x57, 0x8B, 0xF1, 0x68}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessModel_AllocateCounts), "MapAccess::MapAccessModel::AllocateCounts (0x19C04690)"},
    {0x19C046C0, {0x8B, 0x01, 0x50, 0xE8, 0x98}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessModel_FreeCounts), "MapAccess::MapAccessModel::FreeCounts (0x19C046C0)"},
    {0x19C046D0, {0x8B, 0x4C, 0x24, 0x04, 0x83}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessModel_SortSymbols), "MapAccess::MapAccessModel::SortSymbols (0x19C046D0)"},
    {0x19C04790, {0x53, 0x55, 0x56, 0x8B, 0x74}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessModel_Rescale), "MapAccess::MapAccessModel::Rescale (0x19C04790)"},
    {0x19C047F0, {0x6A, 0xFF, 0x68, 0x18, 0x68}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessModel_Construct), "MapAccess::MapAccessModel::Construct (0x19C047F0)"},
    {0x19C04860, {0x6A, 0xFF, 0x68, 0x38, 0x68}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessModel_Destruct), "MapAccess::MapAccessModel::Destruct (0x19C04860)"},
    {0x19C04BB0, {0x83, 0xEC, 0x44, 0x53, 0x55}, reinterpret_cast<void *>(S4R_MapAccessPackedEncoder_WriteBlockHeader), "MapAccess::MapAccessPackedEncoder::WriteBlockHeader (0x19C04BB0)"},
    {0x19C04CE0, {0x8B, 0x44, 0x24, 0x08, 0x53}, reinterpret_cast<void *>(S4R_MapAccessPackedEncoder_EmitLiterals), "MapAccess::MapAccessPackedEncoder::EmitLiterals (0x19C04CE0)"},
    {0x19C04DB0, {0x8B, 0x44, 0x24, 0x08, 0x53}, reinterpret_cast<void *>(S4R_MapAccessPackedEncoder_EmitRun), "MapAccess::MapAccessPackedEncoder::EmitRun (0x19C04DB0)"},
    {0x19C050C0, {0x8B, 0xC1, 0x56, 0x8B, 0x74}, reinterpret_cast<void *>(S4R_MapAccessPackedEncoder_AddBits), "MapAccess::MapAccessPackedEncoder::AddBits (0x19C050C0)"},
    {0x19C05130, {0x53, 0x56, 0x8B, 0xF1, 0x57}, reinterpret_cast<void *>(S4R_MapAccessPackedEncoder_Finish), "MapAccess::MapAccessPackedEncoder::Finish (0x19C05130)"},
    {0x19C05200, {0x6A, 0xFF, 0x68, 0x58, 0x68}, reinterpret_cast<void *>(S4R_MapAccessPackedDecoderTable_Construct), "MapAccess::MapAccessPackedDecoder::Table::Construct (0x19C05200)"},
    {0x19C05270, {0x6A, 0xFF, 0x68, 0x78, 0x68}, reinterpret_cast<void *>(S4R_MapAccessPackedDecoderTable_Destruct), "MapAccess::MapAccessPackedDecoder::Table::Destruct (0x19C05270)"},
    {0x19C052D0, {0x6A, 0xFF, 0x68, 0x98, 0x68}, reinterpret_cast<void *>(S4R_MapAccessPackedDecoder_Construct), "MapAccess::MapAccessPackedDecoder::Construct (0x19C052D0)"},
    {0x19C05340, {0x6A, 0xFF, 0x68, 0xB8, 0x68}, reinterpret_cast<void *>(S4R_MapAccessPackedDecoder_Destruct), "MapAccess::MapAccessPackedDecoder::Destruct (0x19C05340)"},
    {0x19C053A0, {0x81, 0xEC, 0x64, 0x04, 0x00}, reinterpret_cast<void *>(S4R_MapAccessPackedDecoder_Decode), "MapAccess::MapAccessPackedDecoder::Decode (0x19C053A0)"},
    {0x19C03090, {0x8B, 0x44, 0x24, 0x10, 0x8B}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessCompressor_CompressCInterface), "MapAccess::MapAccessCompressor::CompressCInterface (0x19C03090)"},
    {0x19C030F0, {0x8B, 0x44, 0x24, 0x14, 0x8B}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessPackedDecoder_DecodeCInterface), "MapAccess::MapAccessPackedDecoder::DecodeCInterface (0x19C030F0)"},
    {0x19C048B0, {0x81, 0xEC, 0x6C, 0x04, 0x00}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessModel_BuildCodeTable), "MapAccess::MapAccessModel::BuildCodeTable (0x19C048B0)"},
    {0x19C02BA0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, reinterpret_cast<void *>(S4R_MapCatalog_RecordA), "MapAccess::MapCatalog::RecordA (0x19C02BA0)"},
    {0x19C02BC0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, reinterpret_cast<void *>(S4R_MapCatalog_RecordB), "MapAccess::MapCatalog::RecordB (0x19C02BC0)"},
    {0x19C02BE0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, reinterpret_cast<void *>(S4R_MapCatalog_RecordC), "MapAccess::MapCatalog::RecordC (0x19C02BE0)"},
    {0x19C02C00, {0x8B, 0x44, 0x24, 0x04, 0x8D}, reinterpret_cast<void *>(S4R_MapCatalog_RecordName), "MapAccess::MapCatalog::RecordName (0x19C02C00)"},
    {0x19C02C20, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_MapCatalog_SetupName), "MapAccess::MapCatalog::SetupName (0x19C02C20)"},
    {0x19C02C30, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_MapCatalog_SetRecordName), "MapAccess::MapCatalog::SetRecordName (0x19C02C30)"},
    {0x19C02C70, {0x8B, 0x54, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_MapCatalog_SetSetupName), "MapAccess::MapCatalog::SetSetupName (0x19C02C70)"},
    {0x19C02D50, {0x8B, 0x44, 0x24, 0x08, 0x8B}, reinterpret_cast<void *>(S4R_MapCatalog_GetFlag1), "MapAccess::MapCatalog::GetFlag1 (0x19C02D50)"},
    {0x19C02D10, {0x8B, 0x44, 0x24, 0x08, 0x8B}, reinterpret_cast<void *>(S4R_MapCatalog_SetFlag1), "MapAccess::MapCatalog::SetFlag1 (0x19C02D10)"},
    {0x19C02D70, {0x8B, 0x44, 0x24, 0x08, 0x8B}, reinterpret_cast<void *>(S4R_MapCatalog_GetFlag2), "MapAccess::MapCatalog::GetFlag2 (0x19C02D70)"},
    {0x19C02D30, {0x8B, 0x44, 0x24, 0x08, 0x8B}, reinterpret_cast<void *>(S4R_MapCatalog_SetFlag2), "MapAccess::MapCatalog::SetFlag2 (0x19C02D30)"},
    {0x19C02B40, {0x83, 0xB9, 0x58, 0x03, 0x00}, reinterpret_cast<void *>(S4R_MapCatalog_ShrinkSetups), "MapAccess::MapCatalog::ShrinkSetups (0x19C02B40)"},
    {0x19C02950, {0x53, 0x8B, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(S4R_MapCatalog_CopyPlayer), "MapAccess::MapCatalog::CopyPlayer (0x19C02950)"},
    {0x19C02F70, {0x83, 0xEC, 0x24, 0x8B, 0x81}, reinterpret_cast<void *>(S4R_MapCatalog_CheckSetupPlayerCells), "MapAccess::MapCatalog::CheckSetupPlayerCells (0x19C02F70)"},
    {0x19C03570, {0x6A, 0xFF, 0x68, 0xA3, 0x67}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessCipher_DecryptFileWithKey), "MapAccess::CBlockCipher::DecryptFileWithKey (0x19C03570)"},
    {0x19C03840, {0x51, 0x8B, 0x44, 0x24, 0x08}, reinterpret_cast<void *>(engine::mapaccess::S4R_MapAccessCipher_XorStringWithKey), "MapAccess::CBlockCipher::XorStringWithKey (0x19C03840)"},
    {0x19C03910, {0x56, 0x57, 0x32, 0xD2, 0xBE}, reinterpret_cast<void *>(io::S4R_CBlockCipher_XorFirstRegisterByte), "MapAccess::CBlockCipher::XorFirstRegisterByte (0x19C03910)"},
};

} /* namespace */

void S4R_InstallMapAccessHooks()
{
    engine::InstallDllHooks("MapAccess.dll", 0x19C00000, kHooks, sizeof kHooks / sizeof kHooks[0]);
}

} /* namespace mapaccess */
} /* namespace engine */
