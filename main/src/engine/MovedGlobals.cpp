#include "MovedGlobals.hpp"

#include <stddef.h>
#include <stdint.h>

#include "../s4.h"

namespace engine {

static const struct {
    const void *place;
    size_t      size;
    const char *name;
} kMoved[] = {
    {reinterpret_cast<const void *>(0x00805E28u), 4, "CAIResourceMap::StepCount"},
    {reinterpret_cast<const void *>(0x00805E2Cu), 4, "CAIResourceMap::CachedThreshold"},
    {reinterpret_cast<const void *>(0x00869D40u), 4, "SpareWordPoolDword"},
    {reinterpret_cast<const void *>(0x009F8CACu), 4, "WalkTables::CellResetPending"},
};

/* whole structures: too large for a watchpoint, so their old places are filled and compared. A stray read gets the fill
   byte, which shows as a crash or another seed trace, though not for certain. */
/* volatile: the places stay data words, which tools/independence.py leaves out; folded into code they would count */
static const struct {
    volatile uintptr_t place;
    size_t      size;
    const char *name;
} kMovedRanges[] = {
    {0x00738A4Cu, 0x40000u, "CObjectList"},
    {0x00795938u, 0x9A70u, "CStatistic"},
    {0x006E4F80u, 0x472F4u, "CBuildingLists"},
    {0x0072C450u, 0x1C44u, "CSettlers"},
    {0x00779890u, 0x100CCu, "CEcoSectorManager"},
    {0x007B441Cu, 0x8u, "campaign screen statics"},
    {0x007B4424u, 0x2u, "campaign screen statics"},
    {0x007B442Au, 0x1u, "campaign screen statics"},
    {0x007B4430u, 0x60u, "campaign screen statics"},
    {0x007B4490u, 0x60u, "campaign screen statics"},
    {0x007B44F4u, 0x14u, "campaign screen statics"},
    {0x007B4508u, 0x18u, "campaign screen statics"},
    {0x007B4520u, 0x18u, "campaign screen statics"},
    {0x007B4538u, 0x20u, "campaign screen statics"},
    {0x007B4558u, 0x1u, "campaign screen statics"},
    {0x007B455Cu, 0x4u, "campaign screen statics"},
    {0x007B4560u, 0x1u, "campaign screen statics"},
    {0x007B4564u, 0x4u, "campaign screen statics"},
    {0x007B456Cu, 0x4u, "campaign screen statics"},
    {0x007B4570u, 0x1u, "campaign screen statics"},
    {0x007B4578u, 0x4u, "campaign screen statics"},
    {0x007B457Cu, 0x1u, "campaign screen statics"},
    {0x007B4580u, 0x1u, "campaign screen statics"},
    {0x007B4584u, 0x4u, "campaign screen statics"},
    {0x007B458Cu, 0x4u, "campaign screen statics"},
    {0x007B4590u, 0x4u, "campaign screen statics"},
    {0x007B75C4u, 0xDu, "LobbyScreenState"},
    {0x007B75D3u, 0xF9u, "LobbyScreenState"},
    {0x007B76CEu, 0xEu, "LobbyScreenState"},
    {0x007B76E0u, 0x104Cu, "LobbyScreenState"},
    {0x00A329E0u, 0x16u, "engine and manager pointers"},
    {0x00A329FCu, 0x4u, "engine and manager pointers"},
    {0x00A32A04u, 0x3Cu, "engine and manager pointers"},
    {0x00681CE8u, 0x2u, "LandscapeState"},
    {0x00681CF0u, 0x108u, "LandscapeState"},
    {0x00681DFCu, 0x14u, "LandscapeState"},
    {0x00681E1Cu, 0xB94u, "LandscapeState"},
    {0x00681CECu, 0x4u, "LandscapeState"},
    {0x007B8E6Cu, 0xCu, "state handler variables"},
    {0x007B8EC8u, 0x8u, "state handler variables"},
    {0x007B9398u, 0x28u, "state handler variables"},
    {0x007B93C8u, 0x22u, "state handler variables"},
    {0x00A32618u, 0x64u, "application globals"},
    {0x00A3267Cu, 0x4u, "application globals"},
    {0x00A32680u, 0x14u, "application globals"},
    {0x00A32694u, 0x28u, "application globals"},
    {0x00A326C0u, 0x4u, "application globals"},
    {0x00A326C8u, 0x8u, "application globals"},
    {0x00A326DCu, 0x34u, "application globals"},
    {0x00794B88u, 0xCu, "input processor statics"},
    {0x00794C18u, 0x1u, "input processor statics"},
    {0x00794C20u, 0x2E0u, "input processor statics"},
    {0x00794F00u, 0x19u, "input processor statics"},
    {0x00794F20u, 0x2Cu, "input processor statics"},
    {0x00794F58u, 0x8u, "input processor statics"},
    {0x00794F60u, 0xF0u, "magic config objects"},
    {0x00795080u, 0x78u, "magic config objects"},
    {0x00795108u, 0x28u, "magic config objects"},
    {0x00795140u, 0x50u, "magic config objects"},
    {0x007951C0u, 0x28u, "magic config objects"},
    {0x007951F8u, 0xC8u, "magic config objects"},
    {0x007952E0u, 0x50u, "magic config objects"},
    {0x00795350u, 0x50u, "magic config objects"},
    {0x007953D0u, 0x28u, "magic config objects"},
    {0x00795408u, 0x50u, "magic config objects"},
    {0x00795468u, 0xF0u, "magic config objects"},
    {0x00795568u, 0x50u, "magic config objects"},
    {0x007955E8u, 0x78u, "magic config objects"},
    {0x007956A0u, 0xC8u, "magic config objects"},
    {0x00795778u, 0x50u, "magic config objects"},
    {0x007957D8u, 0x50u, "magic config objects"},
    {0x00795838u, 0x28u, "magic config objects"},
    {0x00795870u, 0x50u, "magic config objects"},
    {0x007958D0u, 0x50u, "magic config objects"},
    {0x007B89ECu, 0x4u, "system information and singletons"},
    {0x007B8A18u, 0x4u, "system information and singletons"},
    {0x007B8A20u, 0x2u, "system information and singletons"},
    {0x007B8A28u, 0x112u, "system information and singletons"},
    {0x007B8B3Cu, 0x4u, "system information and singletons"},
    {0x007B8B44u, 0x4u, "system information and singletons"},
    {0x007B8B4Cu, 0x10u, "system information and singletons"},
    {0x007B8B60u, 0x5u, "system information and singletons"},
    {0x007B8B73u, 0x2u, "system information and singletons"},
    {0x007B8B88u, 0x10u, "configuration strings and campaign progress"},
    {0x007B8BA8u, 0xA0u, "configuration strings and campaign progress"},
    {0x007B8C98u, 0x10u, "configuration strings and campaign progress"},
    {0x007B8CB4u, 0x8u, "configuration strings and campaign progress"},
    {0x007B8CCCu, 0x4u, "configuration strings and campaign progress"},
    {0x007B8CF0u, 0x30u, "configuration strings and campaign progress"},
    {0x007B8E10u, 0x10u, "configuration strings and campaign progress"},
    {0x007B8E50u, 0x10u, "configuration strings and campaign progress"},
    {0x007B8E78u, 0x1u, "trace and report strings"},
    {0x007B8E80u, 0x40u, "trace and report strings"},
    {0x0072C360u, 0xCu, "AI config objects"},
    {0x0072C370u, 0xCu, "AI config objects"},
    {0x0072C380u, 0xCu, "AI config objects"},
    {0x00731DA0u, 0xCu, "AI config objects"},
    {0x00731DB0u, 0xCu, "AI config objects"},
    {0x00731DC0u, 0xCu, "AI config objects"},
    {0x00731DD0u, 0xCu, "AI config objects"},
    {0x00732C60u, 0xCu, "AI config objects"},
    {0x00732C70u, 0xCu, "AI config objects"},
    {0x007D2820u, 0xCu, "AI config objects"},
    {0x007D2838u, 0xCu, "AI config objects"},
    {0x007D2848u, 0xCu, "AI config objects"},
    {0x007D2858u, 0xCu, "AI config objects"},
    {0x007D2868u, 0xCu, "AI config objects"},
    {0x007D2878u, 0xCu, "AI config objects"},
    {0x007D2888u, 0xCu, "AI config objects"},
    {0x007D2898u, 0xCu, "AI config objects"},
    {0x007D28A8u, 0xCu, "AI config objects"},
    {0x007D28B8u, 0xCu, "AI config objects"},
    {0x007D28C8u, 0xCu, "AI config objects"},
    {0x007D28D8u, 0xCu, "AI config objects"},
    {0x007D28E8u, 0xCu, "AI config objects"},
    {0x007D2900u, 0xCu, "AI config objects"},
    {0x007D2910u, 0xCu, "AI config objects"},
    {0x007D2920u, 0xCu, "AI config objects"},
    {0x007D8958u, 0xCu, "AI config objects"},
    {0x007D8968u, 0xCu, "AI config objects"},
    {0x007D8F98u, 0xCu, "AI config objects"},
    {0x007D8FA8u, 0xCu, "AI config objects"},
    {0x007D8FB8u, 0xCu, "AI config objects"},
    {0x007D8FC8u, 0xCu, "AI config objects"},
    {0x00806FE8u, 0xCu, "AI config objects"},
    {0x00806FF8u, 0xCu, "AI config objects"},
    {0x00807008u, 0xCu, "AI config objects"},
    {0x00807018u, 0xCu, "AI config objects"},
    {0x00807028u, 0xCu, "AI config objects"},
    {0x00807038u, 0xCu, "AI config objects"},
    {0x00807280u, 0xCu, "AI config objects"},
    {0x00807290u, 0xCu, "AI config objects"},
    {0x008072A0u, 0xCu, "AI config objects"},
    {0x008072B0u, 0xCu, "AI config objects"},
    {0x008072C0u, 0xCu, "AI config objects"},
    {0x008072D0u, 0xCu, "AI config objects"},
    {0x008072E0u, 0xCu, "AI config objects"},
    {0x008072F0u, 0xCu, "AI config objects"},
    {0x00807300u, 0xCu, "AI config objects"},
    {0x00807310u, 0xCu, "AI config objects"},
    {0x00807320u, 0xCu, "AI config objects"},
    {0x00807330u, 0xCu, "AI config objects"},
    {0x00807340u, 0xCu, "AI config objects"},
    {0x00807350u, 0xCu, "AI config objects"},
    {0x00807360u, 0xCu, "AI config objects"},
    {0x00807370u, 0xCu, "AI config objects"},
    {0x008076C8u, 0x310u, "player team state"},
    {0x007DA8D8u, 0x48u, "AI resource map"},
    {0x007DA928u, 0x2B500u, "AI resource map"},
    {0x00805E3Cu, 0x4u, "AI resource map"},
    {0x00805E50u, 0x18u, "AI resource map"},
    {0x00805E74u, 0x50u, "AI resource map"},
    {0x00A31C10u, 0x830u, "Winsock state"},
    {0x00A32444u, 0x158u, "Winsock state"},
    {0x00A158A8u, 0x904u, "main menu table"},
    {0x00A094B8u, 0x14u, "GUI refresh variables"},
    {0x00A094CCu, 0x1u, "GUI refresh variables"},
    {0x00A094D0u, 0x1u, "GUI refresh variables"},
    {0x00A094DCu, 0x1u, "GUI refresh variables"},
    {0x00A094E0u, 0x5u, "GUI refresh variables"},
    {0x00A094E7u, 0x2u, "GUI refresh variables"},
    {0x00A094ECu, 0x1u, "GUI refresh variables"},
    {0x00A094F0u, 0x2u, "GUI refresh variables"},
    {0x00A094F4u, 0x1u, "GUI refresh variables"},
    {0x00A094F8u, 0x1u, "GUI refresh variables"},
    {0x00A094FCu, 0x1u, "GUI refresh variables"},
    {0x00A094FFu, 0x2u, "GUI refresh variables"},
    {0x00A09508u, 0x1u, "GUI refresh variables"},
    {0x00A0950Bu, 0x1u, "GUI refresh variables"},
    {0x0081F9E8u, 0x414u, "path search state"},
    {0x0081FE00u, 0x44u, "path search state"},
    {0x0081FEA4u, 0x12900u, "walker influence table"},
    {0x007B42BAu, 0x1u, "add-on screen variables"},
    {0x007B42C0u, 0xC0u, "add-on screen variables"},
    {0x007B4380u, 0x9u, "add-on screen variables"},
    {0x007B438Cu, 0x1u, "add-on screen variables"},
    {0x007B4390u, 0x8u, "add-on screen variables"},
    {0x007B439Au, 0x1u, "add-on screen variables"},
    {0x007B439Cu, 0x1u, "add-on screen variables"},
    {0x007B43A0u, 0x4u, "add-on screen variables"},
    {0x007B43A8u, 0x4u, "add-on screen variables"},
    {0x007B43AEu, 0x1u, "add-on screen variables"},
    {0x007B43B0u, 0x1u, "add-on screen variables"},
    {0x007B43B4u, 0x4u, "add-on screen variables"},
    {0x007B43BCu, 0x5u, "add-on screen variables"},
    {0x007B43C4u, 0x1u, "add-on screen variables"},
    {0x007B43C8u, 0xCu, "add-on screen variables"},
    {0x007B43DCu, 0x40u, "add-on screen variables"},
    {0x007B65C0u, 0x4u, "game settings pointer"},
    {0x007B65D0u, 0x10u, "selection rectangle"},
    {0x007B65E8u, 0x2Cu, "save list variables"},
    {0x007B6618u, 0xFA8u, "save table"},
    {0x00805EC8u, 0x18u, "AI config objects"},
    {0x00805EE0u, 0x18u, "AI config objects"},
    {0x00805EF8u, 0x18u, "AI config objects"},
    {0x00805F10u, 0x18u, "AI config objects"},
    {0x00805F28u, 0x18u, "AI config objects"},
    {0x00805F40u, 0x4u, "AI scripting object"},
    {0x00805F48u, 0xD5Cu, "AI player slots"},
    {0x00806CA8u, 0x18u, "AI config objects"},
    {0x00806CC0u, 0x18u, "AI config objects"},
    {0x00806CD8u, 0x18u, "AI config objects"},
    {0x00806CF0u, 0x18u, "AI config objects"},
    {0x00806D08u, 0x18u, "AI config objects"},
    {0x00806D28u, 0x18u, "AI config objects"},
    {0x00806D40u, 0x18u, "AI config objects"},
    {0x00806D58u, 0x18u, "AI config objects"},
    {0x00806D70u, 0x18u, "AI config objects"},
    {0x00806D88u, 0x18u, "AI config objects"},
    {0x00806DA0u, 0x170u, "AI player slot defaults"},
    {0x00806F10u, 0x18u, "AI config objects"},
    {0x00806F28u, 0x18u, "AI config objects"},
    {0x00806F40u, 0x18u, "AI config objects"},
    {0x00806F58u, 0x18u, "AI config objects"},
    {0x00806F70u, 0x18u, "AI config objects"},
    {0x00806F88u, 0x18u, "AI config objects"},
    {0x00806FA0u, 0x18u, "AI config objects"},
    {0x00806FB8u, 0x18u, "AI config objects"},
    {0x00807048u, 0x1Cu, "AI shaman"},
    {0x00807070u, 0x208u, "AI task force list"},
    {0x0080727Cu, 0x4u, "AI task force list"},
    {0x00807380u, 0x33Cu, "AI watch towers"},
    {0x008079D8u, 0x18010u, "window search state"},
    {0x007D8940u, 0x4u, "AI core"},
    {0x007D8948u, 0x4u, "AI core"},
    {0x007D894Cu, 0x4u, "AI core"},
    {0x007D8950u, 0x4u, "AI core"},
    {0x007D8978u, 0x61Cu, "AI evaluation and area tables"},
    {0x007D8FE0u, 0x88u, "AI manager"},
    {0x007D9070u, 0x15ACu, "AI player pool"},
    {0x007D20A0u, 0x4u, "registry object"},
    {0x007D20B4u, 0x4u, "string table empty text"},
    {0x007D20B8u, 0x1u, "message queue"},
    {0x007D20D0u, 0x10u, "message queue"},
    {0x007D20E0u, 0x64Cu, "text messages"},
    {0x007D2738u, 0xACu, "log stream"},
    {0x007D27E4u, 0xCu, "trace list"},
    {0x007D27FCu, 0x4u, "economy manager pointer"},
    {0x007D2804u, 0x4u, "economy manager count"},
    {0x007D2814u, 0x4u, "dark tribe pointer"},
    {0x007D2938u, 0x6000u, "AI eco sector pool"},
    {0x00779858u, 0x10u, "map nil nodes"},
    {0x0077986Cu, 0x4u, "dark tribe object"},
    {0x00779870u, 0x1u, "name value map holder"},
    {0x00779878u, 0x8u, "name value map holder"},
    {0x00779880u, 0x8u, "name map nil"},
    {0x007792A0u, 0x8u, "script manager pointers"},
    {0x007792ACu, 0x10u, "script manager pointers"},
    {0x007792C0u, 0x4u, "script debug"},
    {0x007792C6u, 0x1u, "script debug"},
    {0x007792ECu, 0x4u, "script manager pointers"},
    {0x007792F8u, 0xF0u, "alert slots"},
    {0x00789968u, 0x2D0u, "effects"},
    {0x00795920u, 0x4u, "net input processor"},
    {0x0079F3C4u, 0x1u, "statistic start flag"},
    {0x007B3F98u, 0x314u, "tutorial"},
    {0x007B45A4u, 0x2000u, "problem description"},
    {0x007B93F4u, 0x4u, "map check object"},
    {0x00A32B74u, 0x8u, "section key map nil"},
    {0x009A4174u, 0x54B38u, "walk tables"},
    {0x009F8CB4u, 0x10800u, "ship buckets"},
    {0x007B872Eu, 0x1u, "menu state statics"},
    {0x007B8730u, 0x8u, "menu state statics"},
    {0x007B873Au, 0x1u, "menu state statics"},
    {0x007B8740u, 0x4u, "menu state statics"},
    {0x007B874Cu, 0x4u, "menu state statics"},
    {0x007B8752u, 0x1u, "menu state statics"},
    {0x007B8754u, 0x1u, "menu state statics"},
    {0x007B8758u, 0x9u, "menu state statics"},
    {0x007B8764u, 0x4u, "menu state statics"},
    {0x007B8770u, 0x41u, "menu state statics"},
    {0x007B87B4u, 0x4u, "menu state statics"},
    {0x007B87C0u, 0x5u, "menu state statics"},
    {0x007B87C8u, 0x60u, "menu state statics"},
    {0x007B882Cu, 0x4u, "menu state statics"},
    {0x007B8832u, 0x1u, "menu state statics"},
    {0x007B8836u, 0x1u, "menu state statics"},
    {0x007B8838u, 0x4u, "menu state statics"},
    {0x007B883Eu, 0x1u, "menu state statics"},
    {0x007B8840u, 0x8u, "menu state statics"},
    {0x007B884Au, 0x1u, "menu state statics"},
    {0x007B884Cu, 0x1u, "menu state statics"},
    {0x007B8850u, 0x4u, "menu state statics"},
    {0x007B8858u, 0x2u, "menu state statics"},
    {0x007B885Cu, 0xBCu, "menu state statics"},
    {0x007B891Cu, 0x5u, "menu state statics"},
    {0x007B8928u, 0x1u, "menu state statics"},
    {0x007B892Cu, 0x1Cu, "menu state statics"},
    {0x007B894Au, 0x1u, "menu state statics"},
    {0x007B894Cu, 0x8u, "menu state statics"},
    {0x007B8956u, 0x1u, "menu state statics"},
    {0x007B8958u, 0x4u, "menu state statics"},
    {0x007B8960u, 0x5u, "menu state statics"},
    {0x007B8968u, 0x40u, "menu state statics"},
    {0x007B89AAu, 0x1u, "menu state statics"},
    {0x007B89ACu, 0x4u, "menu state statics"},
    {0x007B89E0u, 0x4u, "menu state statics"},
    {0x007B89E6u, 0x1u, "menu state statics"},
    {0x007B89E8u, 0x4u, "menu state statics"},
    {0x007B89F0u, 0x14u, "menu state statics"},
    {0x007B8A08u, 0x8u, "menu state statics"},
    {0x00A17A94u, 0x4u, "InGameDialogState"},
    {0x00A17AA0u, 0x5u, "InGameDialogState"},
    {0x00A17AA8u, 0xB0u, "InGameDialogState"},
    {0x00A17B5Cu, 0xCu, "InGameDialogState"},
    {0x00A17B6Cu, 0x5u, "InGameDialogState"},
    {0x00A17B78u, 0x2D0u, "InGameDialogState"},
    {0x00A17E4Cu, 0x8u, "InGameDialogState"},
    {0x00A17E58u, 0x20u, "InGameDialogState"},
    {0x00A17E78u, 0x2B1u, "InGameDialogState"},
    {0x00A18130u, 0x4u, "InGameDialogState"},
    {0x00A1813Cu, 0x5u, "InGameDialogState"},
    {0x00A18144u, 0x11u, "InGameDialogState"},
    {0x00A18158u, 0xACu, "InGameDialogState"},
    {0x00A1820Cu, 0x1u, "InGameDialogState"},
    {0x00A18210u, 0x1u, "InGameDialogState"},
    {0x00A18214u, 0x1u, "InGameDialogState"},
    {0x00A18218u, 0x1u, "InGameDialogState"},
    {0x00A1821Cu, 0x1u, "InGameDialogState"},
    {0x00A18220u, 0x1u, "InGameDialogState"},
    {0x00A18223u, 0x2u, "InGameDialogState"},
    {0x00A18228u, 0x4u, "InGameDialogState"},
    {0x00A18234u, 0x4u, "InGameDialogState"},
    {0x00A1823Cu, 0x14u, "InGameDialogState"},
    {0x00A18258u, 0x4u, "InGameDialogState"},
    {0x00A18262u, 0x12u, "InGameDialogState"},
    {0x00A18276u, 0x1u, "InGameDialogState"},
    {0x007B93F8u, 0xC008u, "CTraceRing"},
    {0x007C5408u, 0xC008u, "CTraceRing"},
    {0x007D1404u, 0xB4u, "MiniMapPaletteState"},
    {0x007D14C0u, 0x4E0u, "MiniMapPaletteState"},
    {0x007D19ACu, 0x6D8u, "CPlayerManager"},
    {0x008327A4u, 0x2104u, "CTilingState"},
    {0x008348B8u, 0x35488u, "CTilingState"}, /* up to SpareWordPoolDword, which kMoved watches */
    {0x00869D44u, 0x1034u, "CTilingState"},
    {0x0086AD7Cu, 0x992E4u, "CTilingState"},
    {0x00904060u, 0xA00E8u, "CTilingState"},
    {0x00A30C90u, 0x5u, "GUI dialog variables"},
    {0x00A30C9Cu, 0x1u, "GUI dialog variables"},
    {0x00A30CA0u, 0x1u, "GUI dialog variables"},
    {0x00A30CA4u, 0x1u, "GUI dialog variables"},
    {0x00A30CA8u, 0x1u, "GUI dialog variables"},
    {0x00A30CB0u, 0x4u, "GUI dialog variables"},
    {0x00A30CB8u, 0x5u, "GUI dialog variables"},
    {0x00A30CC0u, 0x14u, "GUI dialog variables"},
    {0x00A30CD6u, 0x12u, "GUI dialog variables"},
    {0x00A30CE8u, 0x34u, "GUI dialog variables"},
    {0x00A30D1Eu, 0x22u, "GUI dialog variables"},
    {0x00A30D40u, 0x34u, "GUI dialog variables"},
    {0x00A30D76u, 0x22u, "GUI dialog variables"},
    {0x00A30D98u, 0x4u, "GUI dialog variables"},
    {0x00A30D9Cu, 0x1u, "GUI dialog variables"},
    {0x00A30DA0u, 0x88u, "GUI dialog variables"},
    {0x00A30E2Eu, 0x1u, "GUI dialog variables"},
    {0x00A30E38u, 0x1u, "GUI dialog variables"},
    {0x00A30E54u, 0x4u, "GUI dialog variables"},
    {0x007793F0u, 0x1E0u, "SupplyPriorityVars"},
    {0x007795D8u, 0x280u, "SupplyPriorityVars, second part"},
    {0x00789C40u, 0x9B8Cu, "CEndStatistic"},
    {0x0068CDB8u, 0x188u, "CAnimalManager"},
    {0x007B8ED0u, 0x4C4u, "CGameSettings"},
    {0x00A18278u, 0x18A10u, "CMenuItemList"},
    {0x00A09D30u, 0x7F0u, "CTextScroller of the add-on screens"},
    {0x00A0A548u, 0x7F0u, "CTextScroller"},
    {0x0079F3C8u, 0x14BC8u, "CStatisticArchive"},
    {0x00794B98u, 0x6Cu, "CInputProcessor"},
    {0x00794C08u, 0x10u, "CInputProcessor selected ids"},
    {0x00793F20u, 0x18u, "CResourceCollectorInfo"},
    {0x00793F38u, 0x34u, "CPortGoodsOutBarInfo"},
    {0x00793F70u, 0x38u, "CFreeCarrierInfo"},
    {0x00793FA8u, 0xACu, "SBuildingMenu"},
    {0x00794058u, 0x20u, "CVehicleInfo"},
    {0x00794078u, 0x60u, "CStorageSideBarInfo"},
    {0x007940D8u, 0x8u, "CInfoExchangeEx"},
    {0x007940E0u, 0xCu, "CInfoExchangeInt"},
    {0x007940F0u, 0x18u, "CAddSoldierSideBarInfo"},
    {0x00794108u, 0xA0u, "CSettlerProductionInfo"},
    {0x007941A8u, 0x88u, "CMagicSpellSideBarInfo"},
    {0x00794230u, 0x20u, "CBarracksInfo"},
    {0x00794250u, 0x3Cu, "CMilitaryBuildingInfo"},
    {0x00794290u, 0x104u, "CVehicleLoadInfo"},
    {0x00794398u, 0x44u, "CGoodDistributionInfo"},
    {0x007943E0u, 0xC8u, "CEyeCatcherBarInfo"},
    {0x007944A8u, 0x1Cu, "CSmallTempleInfo"},
    {0x007944C8u, 0x88u, "CTransportpriorityInfo"},
    {0x00794550u, 0x44u, "CSpecialistsInfo"},
    {0x00794598u, 0x28u, "CStorageInfo"},
    {0x007945C0u, 0x14u, "CAddVehicleBarInfo"},
    {0x007945D8u, 0x38u, "CFerryLoadInfo"},
    {0x00794610u, 0x34u, "CExtendedMenuInfo"},
    {0x00794648u, 0x14u, "CBuildingInfoEx"},
    {0x00794660u, 0x34u, "CPortInfo"},
    {0x00794698u, 0x28u, "CVehicleProductionInfo"},
    {0x007946C0u, 0x164u, "CGoodsStatisticInfo"},
    {0x00794828u, 0x3Cu, "CWeaponSideBarInfo"},
    {0x00794868u, 0x148u, "CSettlerStatisticInfo"},
    {0x007949B0u, 0x5Cu, "CEconomyGameInfo"},
    {0x00794A10u, 0x10u, "CAddToolSideBarInfo"},
    {0x00794A20u, 0x98u, "CSoldierInfo"},
    {0x00794AB8u, 0x34u, "CResourceUpgradeInfo"},
    {0x00794AF0u, 0x24u, "CBuildingSiteInfo"},
    {0x00794B18u, 0x3Cu, "CPortGoodsTradeBarInfo"},
    {0x00794B58u, 0x2Cu, "CGroupSideBarInfo"},
};
/* the configuration variables, 12 bytes each, now ConfigVariables; volatile as above */
static volatile uintptr_t kMovedConfigVariables[] = {
    0x0072C3E0u, 0x00731E10u, 0x00731E00u, 0x00731E38u, 0x00731E28u, 0x00731E48u, 0x00731E90u, 0x00731E70u,
    0x00731E80u, 0x00731EA0u, 0x00731EB0u, 0x00731E60u, 0x00731ED0u, 0x00731EE8u, 0x00732BA8u, 0x00793CA0u,
    0x00793C90u, 0x007939B0u, 0x00793930u, 0x00793DE0u, 0x00793DF0u, 0x00793A60u, 0x00793E70u, 0x00793E90u,
    0x00793900u, 0x00793950u, 0x00793B50u, 0x00793B40u, 0x00793B00u, 0x007939A0u, 0x00793960u, 0x00793EA0u,
    0x00793940u, 0x007939F0u, 0x00793980u, 0x00793BB0u, 0x00793D30u, 0x00793B20u, 0x00793B90u, 0x00793A50u,
    0x00793910u, 0x00793DD0u, 0x00793AC0u, 0x00793E40u, 0x007938E0u, 0x00793E30u, 0x00793C20u, 0x00793970u,
    0x00793CC0u, 0x00793C70u, 0x00793D00u, 0x007938C0u, 0x00793D10u, 0x00793C50u, 0x00793D40u, 0x00793D50u,
    0x00793890u, 0x00793B70u, 0x00793B80u, 0x00793DA0u, 0x00793A30u, 0x00793990u, 0x00793DC0u, 0x00793810u,
    0x00793E50u, 0x00793F00u, 0x00793AA0u, 0x00793BE0u, 0x00793C30u, 0x00793CD0u, 0x00793E00u, 0x00793A00u,
    0x007938A0u, 0x00793EE0u, 0x00793A80u, 0x007937F0u, 0x00793A10u, 0x00793920u, 0x00793BD0u, 0x00793C60u,
    0x00793E80u, 0x00793C80u, 0x00793BF0u, 0x007938D0u, 0x007937D0u, 0x00793800u, 0x00793EF0u, 0x00793870u,
    0x00793820u, 0x00793880u, 0x00793E20u, 0x00793C40u, 0x00793D60u, 0x007937E0u, 0x00793C00u, 0x00793830u,
    0x00793CF0u, 0x00793A70u, 0x00793B60u, 0x00793AB0u, 0x00793C10u, 0x007938B0u, 0x007939E0u, 0x00793D80u,
    0x00793BA0u, 0x00793AF0u, 0x00793B30u, 0x00793860u, 0x007939D0u, 0x00793CE0u, 0x00793EC0u, 0x00793E60u,
    0x00793D90u, 0x00793850u, 0x00793AD0u, 0x00793EB0u, 0x007939C0u, 0x00793D20u, 0x00793AE0u, 0x00793F10u,
    0x00793A40u, 0x007938F0u, 0x00793A20u, 0x00793840u, 0x00793E10u, 0x00793ED0u, 0x00793CB0u, 0x00793BC0u,
    0x00793A90u, 0x00793D70u, 0x00793DB0u, 0x00793B10u, 0x007951E8u, 0x00795190u, 0x00795070u, 0x007952D0u,
    0x007953B0u, 0x007953A0u, 0x007952C0u, 0x007951B0u, 0x00795680u, 0x007955B8u, 0x007958C0u, 0x007951A0u,
    0x007950F8u, 0x007953C0u, 0x00795660u, 0x00795458u, 0x007955D8u, 0x00795340u, 0x00795558u, 0x00795670u,
    0x00795828u, 0x007957C8u, 0x00795130u, 0x00795690u, 0x007953F8u, 0x007955C8u, 0x00795330u, 0x00795860u,
    0x00795768u, 0x00795050u, 0x00795060u, 0x0079F3B8u, 0x0079F3A8u, 0x007B65A8u, 0x007B4598u, 0x007B89D0u,
    0x007B8D90u, 0x007B8D80u, 0x007B8D20u, 0x007B8DB0u, 0x007B8B78u, 0x007B8E60u, 0x007B8DC0u, 0x007B8CA8u,
    0x007B8D60u, 0x007B8E00u, 0x007B8E20u, 0x007B8C88u, 0x007B8CE0u, 0x007B8E30u, 0x007B8C78u, 0x007B8D70u,
    0x007B8C68u, 0x007B8D50u, 0x007B8DF0u, 0x007B8DE0u, 0x007B8D40u, 0x007B8E40u, 0x007B8CC0u, 0x007B8CD0u,
    0x007B8C48u, 0x007B8DA0u, 0x007B8DD0u, 0x007B8D30u, 0x007B8B98u, 0x007B8C58u, 0x007D20C0u, 0x00805E40u,
    0x00805E68u, 0x00805E30u, 0x00A31AE0u, 0x00A31BA8u, 0x00A31B88u, 0x00A31B78u, 0x00A31B48u, 0x00A31B98u,
    0x00A31B38u, 0x00A31B58u, 0x00A31BB8u, 0x00A31B28u, 0x00A31BC8u, 0x00A31B18u, 0x00A31B08u, 0x00A31B68u,
    0x00A31AF8u, 0x00A31BE8u, 0x00A31BD8u,
};
static constexpr unsigned kConfigVariableCount = sizeof(kMovedConfigVariables) / sizeof(kMovedConfigVariables[0]);
static constexpr size_t   kConfigVariableSize  = 0x0C;
static bool g_configVariableWritten[kConfigVariableCount];
static constexpr unsigned kRangeCount = sizeof(kMovedRanges) / sizeof(kMovedRanges[0]);
static constexpr uint8_t  kFill       = 0xCD;
static bool g_filled;
static bool g_rangeWritten[kRangeCount];

static const unsigned kCount = sizeof(kMoved) / sizeof(kMoved[0]);
static_assert(kCount <= 4, "the processor has four watchpoints");
static bool g_written[kCount];

static LONG CALLBACK OnWatchpoint(EXCEPTION_POINTERS *info)
{
    const DWORD hit = info->ContextRecord->Dr6 & 0xF;
    if (info->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP || hit == 0)
        return EXCEPTION_CONTINUE_SEARCH;
    for (unsigned n = 0; n < kCount; n++) {
        if ((hit & (1u << n)) != 0 && !g_written[n]) {
            g_written[n] = true;
            S4R_Log("moved global accessed at its old place: %s, by the instruction before %08X", kMoved[n].name,
                    static_cast<unsigned>(info->ContextRecord->Eip));
        }
    }
    info->ContextRecord->Dr6 = 0;
    return EXCEPTION_CONTINUE_EXECUTION;
}

void MovedGlobals::Watch()
{
    char value[4];
    if (GetEnvironmentVariableA("S4REBUILD_WATCHMOVED", value, sizeof value) == 0)
        return;

    for (const auto &range : kMovedRanges)
        __builtin_memset(reinterpret_cast<void *>(static_cast<uintptr_t>(range.place)), kFill, range.size);
    for (const auto &place : kMovedConfigVariables)
        __builtin_memset(reinterpret_cast<void *>(static_cast<uintptr_t>(place)), kFill, kConfigVariableSize);
    g_filled = true;
    S4R_Log("moved globals: filled %u old structures", kRangeCount);

    AddVectoredExceptionHandler(1, OnWatchpoint);
    CONTEXT context = {};
    context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    DWORD *const address[4] = {&context.Dr0, &context.Dr1, &context.Dr2, &context.Dr3};
    for (unsigned n = 0; n < kCount; n++) {
        *address[n] = static_cast<DWORD>(reinterpret_cast<uintptr_t>(kMoved[n].place));
        context.Dr7 |= 1u << (2 * n);                       /* enabled for this thread */
        context.Dr7 |= 3u << (16 + 4 * n);                  /* on reads and writes */
        context.Dr7 |= (kMoved[n].size == 4 ? 3u : 0u) << (18 + 4 * n); /* four bytes, else one */
    }
    const BOOL set = SetThreadContext(GetCurrentThread(), &context);
    S4R_Log("moved globals: %s %u old places", set ? "watching" : "could not watch", kCount);
}

void MovedGlobals::Check()
{
    if (!g_filled)
        return;
    for (unsigned n = 0; n < kRangeCount; n++) {
        const uint8_t *const place = reinterpret_cast<const uint8_t *>(kMovedRanges[n].place);
        for (size_t offset = 0; offset < kMovedRanges[n].size && !g_rangeWritten[n]; offset++) {
            if (place[offset] != kFill) {
                g_rangeWritten[n] = true;
                S4R_Log("moved structure written at its old place: %s, offset 0x%X", kMovedRanges[n].name,
                        static_cast<unsigned>(offset));
            }
        }
    }
    for (unsigned n = 0; n < kConfigVariableCount; n++) {
        const uint8_t *const place = reinterpret_cast<const uint8_t *>(kMovedConfigVariables[n]);
        for (size_t offset = 0; offset < kConfigVariableSize && !g_configVariableWritten[n]; offset++) {
            if (place[offset] != kFill) {
                g_configVariableWritten[n] = true;
                S4R_Log("moved configuration variable written at its old place: %u, offset 0x%X", n, static_cast<unsigned>(offset));
            }
        }
    }
}

} // namespace engine
