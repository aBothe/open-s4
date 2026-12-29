/* game/MaterialTooltip.hpp - MaterialTooltip (a guess: the original has no name): one record per material kind with the
   tooltip text ids that the statistic dialogs show for it. The original has eight identical copies of the table of 43
   records of 20 bytes (0x5F9994, 0x5FAA00, 0x5FAE30, 0x5FB9EC, 0x5FC00C, 0x5FC748, 0x5FE9A8, 0x601698), one per source
   file; this is the one copy. Namespace game. */
#ifndef S4R_GAME_MATERIALTOOLTIP_HPP
#define S4R_GAME_MATERIALTOOLTIP_HPP

#include <stdint.h>

namespace game {

struct MaterialTooltip {
    static constexpr int kCount = 43;

    int32_t unread[3]; /* not read by the dialogs' tooltip code */
    int32_t text;
    int32_t text2;

    static const MaterialTooltip &Of(int32_t kind);
};

inline constexpr MaterialTooltip kMaterialTooltips[MaterialTooltip::kCount] = {
    {{0, 0, 0}, 0, 0},
    {{411, 496, 497}, 1610, 1611},
    {{410, 494, 495}, 1612, 1613},
    {{409, 492, 493}, 1614, 1615},
    {{436, 407, 394}, 1616, 1617},
    {{435, 490, 491}, 1618, 1619},
    {{433, 488, 489}, 1620, 1621},
    {{445, 402, 388}, 1662, 1663},
    {{432, 486, 487}, 1622, 1623},
    {{430, 484, 485}, 1624, 1625},
    {{420, 480, 481}, 1626, 1627},
    {{428, 478, 479}, 1632, 1633},
    {{427, 476, 477}, 1634, 1635},
    {{426, 474, 475}, 1636, 1637},
    {{444, 386, 387}, 1640, 1641},
    {{425, 472, 473}, 1638, 1639},
    {{424, 470, 471}, 1642, 1643},
    {{423, 468, 469}, 1664, 1665},
    {{443, 400, 397}, 1644, 1645},
    {{422, 466, 467}, 1646, 1647},
    {{434, 498, 499}, 1650, 1651},
    {{408, 464, 465}, 1648, 1649},
    {{442, 403, 393}, 1652, 1653},
    {{413, 462, 463}, 1654, 1655},
    {{421, 460, 461}, 1656, 1657},
    {{441, 401, 389}, 1658, 1659},
    {{419, 458, 459}, 1660, 1661},
    {{440, 399, 396}, 1630, 1631},
    {{439, 405, 391}, 1666, 1667},
    {{438, 398, 390}, 1668, 1669},
    {{418, 456, 457}, 1670, 1671},
    {{437, 406, 392}, 1672, 1673},
    {{431, 404, 395}, 1674, 1675},
    {{417, 454, 455}, 1676, 1677},
    {{414, 452, 453}, 1678, 1679},
    {{416, 450, 451}, 1680, 1681},
    {{415, 448, 449}, 1682, 1683},
    {{412, 446, 447}, 1684, 1685},
    {{533, 535, 534}, 271, 272},
    {{539, 541, 540}, 274, 275},
    {{536, 538, 537}, 269, 270},
    {{542, 544, 543}, 276, 277},
    {{545, 547, 546}, 278, 279},
};
static_assert(sizeof(MaterialTooltip) == 20, "MaterialTooltip: 20 bytes per kind");

inline const MaterialTooltip &MaterialTooltip::Of(int32_t kind)
{
    return kMaterialTooltips[kind];
}

}

#endif
