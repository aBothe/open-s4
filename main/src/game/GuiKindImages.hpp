/* game/GuiKindImages.hpp - four lookup helpers of the GUI refresh functions: the statistic image of a race and a type (0x5706B0),
   the type text (0x571A90), the material image of a kind (0x572190) and the image of an owner and a kind (0x571720). See
   GuiKindImages.cpp. The class has static members; the cdecl hooks are at the end of this file. */
#ifndef S4R_GUIKINDIMAGES_HPP
#define S4R_GUIKINDIMAGES_HPP

#include "msvc6.h"

namespace game {
class GuiKindImages {
public:
    /* 0x5706B0 (cdecl, three arguments: race, type and flag; ret 0): the image of the statistic for the race and the type. The flag is
       taken as a byte: a nonzero low byte adds the step of the cell. */
    static int32_t StatisticImage(int32_t race, int32_t type, int32_t flag);

    /* 0x571A90 (cdecl, two arguments: race and type; ret 0): the text of the type from the text manager. The empty text (0x6829C4) when
       the text manager does not exist (0xA32A3C) or the type has no text. */
    static const char *TypeText(int32_t race, int32_t type);

    /* 0x572190 (cdecl, one argument: the material kind; ret 0): the image of the kind. The empty kinds (0 and 0x2B and above) give 429. */
    static int32_t MaterialImage(int32_t kind);

    /* 0x571720 (cdecl, two arguments: owner and kind; ret 0): the image of the owner and the kind. Kinds outside 3..0x52 give 0. */
    static int32_t OwnerKindImage(int32_t owner, int32_t kind);
};
}

/* the hook entries (cdecl; the same arguments and ret 0 as the originals) */
int32_t CC_CDECL S4R_GuiKindImages_StatisticImage(int32_t race, int32_t type, int32_t flag); /* 0x5706B0 */
const char *CC_CDECL S4R_GuiKindImages_TypeText(int32_t race, int32_t type);                /* 0x571A90 */
int32_t CC_CDECL S4R_GuiKindImages_MaterialImage(int32_t kind);                              /* 0x572190 */
int32_t CC_CDECL S4R_GuiKindImages_OwnerKindImage(int32_t owner, int32_t kind);             /* 0x571720 */

#endif
