/* game/SGameMessage.hpp - SGameMessage */
#ifndef S4R_GAME_SGAMEMESSAGE_HPP
#define S4R_GAME_SGAMEMESSAGE_HPP

#include <stdint.h>

namespace game {

/* One message on the screen (0x24 bytes, allocated with the game's new, zeroed). */
struct SGameMessage {
    int      textId;      /* +0x00: text id (0x2A7: a chat line, 0xEFC: a given text; both carry their own text) */
    int      param;       /* +0x04: the sender / player; messages with equal id, param and position are duplicates */
    int      pad8;
    int      timer;       /* +0x0C: ticks left in units of 20 game ticks; -1: stays until it is read */
    int      posX;        /* +0x10: position to jump to (event 0x13 lParam) */
    int      posY;        /* +0x14: (event 0x13 wParam) */
    int      cls;         /* +0x18: classification: 0xA5..0xA8, or 0x1F9..0x200 for a player */
    uint8_t  hasPos;      /* +0x1C */
    uint8_t  reclassify;  /* +0x1D: removed again by PurgeUnclassified when its classification is switched off */
    uint8_t  hidden;      /* +0x1E: read, no longer shown */
    uint8_t  pad1f;
    char    *text;        /* +0x20: formatted text, or NULL (then the text manager's text of textId) */
};

} /* namespace game */

#endif
