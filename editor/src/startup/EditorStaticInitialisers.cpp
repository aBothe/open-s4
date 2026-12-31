/* EditorStaticInitialisers.cpp - the static initialisers and atexit destructors of S4Editor.exe (see EditorStaticInitialisers.hpp).
 *
 * The init table (0x44F004 to 0x44F0A8, 42 entries; 0x44F000 and 0x44F0AC are the zero sentinels of the C runtime's table).
 * Entry -> body, in the table's order:
 *   0x4050B0 jmp 0x4050C0   application::StoreScaledValueFirst (a constant stored in 0x46378C)
 *   0x405490 jmp 0x4054A0   application::StoreScaledValueSecond (0x46ACA4)
 *   0x4054C0 .. 0x405500    iostream object (dropped)
 *   0x410DB0, 0x410DF0      iostream objects (dropped)
 *   0x411190                util::Crc32::InitTable (the CRC-32 table; its exit registration is util::Crc32::AtExitNoOp)
 *   0x411260 jmp 0x411270   tools::S4R_ToolStoreScaledValueA
 *   0x411290, 0x4112D0      iostream objects (dropped)
 *   0x411420 jmp 0x411430   tools::S4R_ToolStoreScaledValueB
 *   0x411450, 0x411490      iostream objects (dropped)
 *   0x4114D0 jmp 0x4114E0   tools::S4R_ToolStoreMapCellCount
 *   0x411500 jmp 0x411510   views::S4R_HexOffsetTable_Fill of 0x46CEE8
 *   0x411520 jmp 0x411530   the ground flag bytes (S4R_InitialiseGroundFlags)
 *   0x411600 jmp 0x411610   tools::S4R_ToolPalette_Construct of 0x474C28
 *   0x411A20 jmp 0x411A30   mapsupport::S4R_RandomMapSetup_Construct of 0x485580
 *   0x424F70 jmp 0x424F80   views::S4R_StoreScaledValueAt48DB38
 *   0x425240 jmp 0x425250   views::S4R_StoreScaledValueAt48DB40
 *   0x425270, 0x4252B0      iostream objects (dropped)
 *   0x426730 jmp 0x426740   views::S4R_StoreScaledValueAt48F58C
 *   0x426760, 0x4267A0      iostream objects (dropped)
 *   0x4267E0 jmp 0x4267F0   info::StartTickMeasurement
 *   0x42A350 jmp 0x42A360   editing::S4R_ScaledValueToGlobal4A474C
 *   0x42DD60, 0x42DDA0      iostream objects (dropped)
 *   0x42E1B0, 0x42E1F0      iostream objects (dropped)
 *   0x42E230                S4R_InitialiseArchive; then the atexit registration of S4R_CloseArchiveAtExit (0x42E250)
 *   0x42FF20, 0x42FF60      iostream objects (dropped)
 *   0x42FFA0                util::Crc32::InitTable again: the flag byte is set, so the table is not built twice
 *   0x430C10, 0x430C50      iostream objects (dropped)
 *   0x430580 jmp 0x430590   S4R_InitialiseStandardStreamsEntry (the standard streams, 0x59EC00 in S4_Main.exe)
 *   0x434040, 0x434080      iostream objects (dropped)
 *
 * The 24 iostream objects are the MSVC6 <iostream> objects of the program's translation units: each entry calls the
 * constructor of ios_base::Init or of _Winit (MSVCP60) and registers its destructor. They are dropped, because the rebuilt
 * editor uses no iostream: the DLL links no MSVCP60 import, its sources are compiled with -nostdinc++ (no <iostream>), and
 * the only references to ios_base or _Winit in the exe's listings are these 24 entries and their destructors. Their
 * destructors (the flush of cout and the other standard streams) are therefore not in RunAtexitDestructors.
 *
 * The atexit registrations of the table: 0x431950 (the CRC table, a bare ret: util::Crc32::AtExitNoOp) and 0x42E260 (the
 * archive, CloseArchive). */

#include "startup/EditorStaticInitialisers.hpp"

#include "msvc6_crt.h"
#include "Original.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "editing/EditingScaledValue.hpp"
#include "files/ArchiveEntryPoints.hpp"
#include "info/TickMeasurement.hpp"
#include "io/OpenFileList.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "mapsupport/RandomMapSetupConstruct.hpp"
#include "startup/EditorStartupGlobals.hpp"
#include "tools/ToolCellFunctions.hpp"
#include "tools/ToolPalette.hpp"
#include "util/Crc32.hpp"
#include "views/HexOffsetTable.hpp"
#include "views/ViewScaledValues.hpp"

/* the MSVCRT.dll import the exe's entry (0x44462A) calls first: __set_app_type(2), 2 = a GUI application */
extern "C" void __cdecl __set_app_type(int appType);

namespace editor::startup {

namespace {

/* the C runtime's modes that the exe's entry sets before its static initialisers run (0x444657 and 0x4446AD of the
 * listing): the application type, then _controlfp(0x10000, 0x30000), precision control 53 bits (_PC_53, _MCW_PC), which
 * the float ports rely on. The entry's other steps (fmode, commode, adjust_fdiv, usermatherr) are not repeated here. */
void SetStartupModes()
{
    constexpr int kGuiApplication = 2;
    constexpr unsigned kPrecisionControl53Bits = 0x10000;
    constexpr unsigned kPrecisionControlMask = 0x30000;
    __set_app_type(kGuiApplication);
    crt_controlfp(kPrecisionControl53Bits, kPrecisionControlMask);
}

/* one byte of the ground type table (0x485130 to 0x4851C1) and the value that 0x411530 writes there */
struct GroundFlagWrite {
    uintptr_t address;
    uint8_t value;
};

/* 0x411530 to 0x4115F8, in the listing's order. Nine ground types get 0x12, the others 1, 5 or 0x11. */
constexpr GroundFlagWrite kGroundFlagWrites[] = {
    {0x485130, 0x12}, {0x485131, 0x12}, {0x485132, 0x12}, {0x485133, 0x12}, {0x485134, 0x12},
    {0x485135, 0x12}, {0x485136, 0x12}, {0x485137, 0x12}, {0x485138, 0x12},
    {0x485140, 0x01}, {0x485160, 0x01}, {0x485150, 0x05}, {0x485141, 0x05}, {0x485151, 0x05},
    {0x4851B1, 0x11}, {0x485153, 0x05}, {0x485148, 0x01}, {0x485149, 0x01}, {0x485142, 0x01},
    {0x4851B0, 0x11}, {0x485180, 0x11}, {0x485181, 0x11}, {0x485145, 0x01}, {0x485170, 0x01},
    {0x485171, 0x01}, {0x485144, 0x01}, {0x4851C0, 0x01}, {0x4851C1, 0x01}, {0x485147, 0x01},
    {0x485190, 0x01}, {0x485191, 0x01}, {0x485192, 0x01}, {0x485193, 0x01}, {0x48514C, 0x01},
    {0x48514D, 0x01},
};

} // namespace

/* 0x411530 (cdecl, no arguments; ret): the listing writes the bytes one by one; the addresses are distinct, so the order
 * does not change the result. */
void CC_CDECL S4R_InitialiseGroundFlags()
{
    for (const GroundFlagWrite &write : kGroundFlagWrites)
        OriginalGlobal<uint8_t>(write.address) = write.value;
}

/* 0x411510 (cdecl, no arguments; ret): the object of 0x46CEE8 is the one 0x4252F0 fills */
void CC_CDECL S4R_InitialiseHexOffsetTable()
{
    views::S4R_HexOffsetTable_Fill(OriginalPointer<views::HexOffsetTable>(0x46CEE8));
}

/* 0x411610 (cdecl, no arguments; ret): the ToolPalette object at 0x474C28 is constructed in place */
void CC_CDECL S4R_InitialiseToolPalette()
{
    tools::S4R_ToolPalette_Construct(OriginalPointer<tools::ToolPalette>(0x474C28));
}

/* 0x411A30 (cdecl, no arguments; ret): the random map setup object at 0x485580 */
void CC_CDECL S4R_InitialiseRandomMapSetup()
{
    mapsupport::S4R_RandomMapSetup_Construct(&mapsupport::RandomMapSetup::Instance());
}

/* 0x42E240 (cdecl, no arguments; ret): InitialiseArchive(0x4A87B8, four slots). The listing pushes 4 and sets ecx, edx is
 * not read by the callee. */
void CC_CDECL S4R_InitialiseArchive()
{
    InitialiseArchive(ArchiveObject(), nullptr, 4);
}

/* 0x42E260 (cdecl, no arguments; ret): the atexit destructor of the archive, CloseArchive of 0x4A87B8 */
void CC_CDECL S4R_CloseArchiveAtExit()
{
    CloseArchive(ArchiveObject());
}

/* 0x430590 (cdecl, no arguments; ret): the listing sets ecx to 0x4A9B82 and jumps to 0x4305A0, whose replacement
 * (S4R_io_InitialiseStandardStreams) does not take that value. */
void CC_CDECL S4R_InitialiseStandardStreamsEntry()
{
    S4R_io_InitialiseStandardStreams();
}

/* the table's static initialisers in the table's order (the iostream objects are dropped, see the file header) */
void RunStaticInitialisers()
{
    SetStartupModes();                                    /* 0x444657 and 0x4446AD, before the table (_initterm, 0x4446E5) */
    application::StoreScaledValueFirst();                 /* 0x4050B0 -> 0x4050C0 */
    application::StoreScaledValueSecond();                /* 0x405490 -> 0x4054A0 */
    S4R_Crc32_InitTable();                                /* 0x411190 */
    ::editor::tools::S4R_ToolStoreScaledValueA();         /* 0x411260 -> 0x411270 */
    ::editor::tools::S4R_ToolStoreScaledValueB();         /* 0x411420 -> 0x411430 */
    ::editor::tools::S4R_ToolStoreMapCellCount();         /* 0x4114D0 -> 0x4114E0 */
    S4R_InitialiseHexOffsetTable();                       /* 0x411500 -> 0x411510 */
    S4R_InitialiseGroundFlags();                          /* 0x411520 -> 0x411530 */
    S4R_InitialiseToolPalette();                          /* 0x411600 -> 0x411610 */
    S4R_InitialiseRandomMapSetup();                       /* 0x411A20 -> 0x411A30 */
    ::editor::views::S4R_StoreScaledValueAt48DB38();      /* 0x424F70 -> 0x424F80 */
    ::editor::views::S4R_StoreScaledValueAt48DB40();      /* 0x425240 -> 0x425250 */
    ::editor::views::S4R_StoreScaledValueAt48F58C();      /* 0x426730 -> 0x426740 */
    ::editor::info::StartTickMeasurement();               /* 0x4267E0 -> 0x4267F0 */
    ::editor::editing::S4R_ScaledValueToGlobal4A474C();   /* 0x42A350 -> 0x42A360 */
    S4R_InitialiseArchive();                              /* 0x42E230 -> 0x42E240 */
    S4R_Crc32_InitTable();                                /* 0x42FFA0: the table is built already (flag byte) */
    S4R_InitialiseStandardStreamsEntry();                 /* 0x430580 -> 0x430590 */
}

/* the atexit destructors of the table, last registered first: the archive (0x42E260), then the CRC table's no-op
 * (0x431950, registered by 0x411190 before the archive) */
void RunAtexitDestructors()
{
    S4R_CloseArchiveAtExit();                             /* 0x42E260 */
    S4R_Crc32_AtExitNoOp();                               /* 0x431950 (bare ret) */
}

} // namespace editor::startup
