/* game/objects/DrawRecordConstants.hpp - the draw record that the objects' StepAndDraw (virtual slot 5) steps fill: the out block
   0x732C98 (the image the gfx manager writes, returned to the caller) and the globals the steps set after it. Shared by CBuilding,
   CPile, CDecoObject, CStone, CCart, CWheeler, CVehicle, CShip, CCatapult, CWarShip, CFerryShip and CTransportShip.
   The names are the uses seen in those files; the meaning of the flag and the kind bytes is a guess. The two pick flags are the
   bytes that run the screen-value recording (0x470E50, RecordOnScreenValue) before the draw. Only addresses that two or more of
   these files use are here; a file's own global keeps its macro in its .cpp (CBuilding's DRAW_DWORD_F0 at 0x732CF0). */
#ifndef S4R_DRAWRECORDCONSTANTS_HPP
#define S4R_DRAWRECORDCONSTANTS_HPP

#include "msvc6.h"

namespace game::simulation::draw {

/* the out block: the image record (the role's slot 5 or the gfx manager writes it, StepAndDraw returns its address) */
constexpr uint32_t kRecordBlock = 0x00732C98u;
/* the frame byte: CShip and CFerryShip clear it or store the health frame, CCatapult and CWarShip the ratio */
constexpr uint32_t kFrameByte   = 0x00732CACu;
/* the level byte: CCatapult and CWarShip store the level there */
constexpr uint32_t kLevelByte   = 0x00732CADu;
/* the second kind byte: 0x1C for a building with field14 bit 0x200, 0x49/0x5A (cart) and 0x1B/0x59 (ship) for the state bits */
constexpr uint32_t kStateKind   = 0x00732CAEu;
/* the second sprite's dword: CCart and CWheeler set it to 0xFFFE minus a product, CBuilding clears it */
constexpr uint32_t kDwordF4     = 0x00732CF4u;
/* the kind byte of the drawn object (CDecoObject writes its kind, CStone 0x10, the vehicles 4 or 2) */
constexpr uint32_t kKind        = 0x00732F60u;
/* the draw flag: 1 when (field14 & 0x80100) == 0x100, the same test in every writer */
constexpr uint32_t kFlag        = 0x00732F62u;
/* the record byte: record[0] of the object's table entry (CShip, CWheeler, CCart) */
constexpr uint32_t kRecordByte  = 0x00732F63u;
/* the byte at the object's +0x45, copied by CShip, CWheeler and CCart */
constexpr uint32_t kByte45      = 0x00732F64u;
/* the sprite's direction: the object's byte at +0x44 */
constexpr uint32_t kDirection   = 0x00732F65u;
/* the two pick flags (bytes): either one nonzero runs RecordOnScreenValue (0x470E50); CShip and CCart name them flags A and B */
constexpr uint32_t kPickFlagA   = 0x00794C02u;
constexpr uint32_t kPickFlagB   = 0x00794BCCu;

}

#endif
