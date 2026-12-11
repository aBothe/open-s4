/* game/CTextMsgHandler.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CTEXTMSGHANDLER_HPP
#define S4R_CTEXTMSGHANDLER_HPP

#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/IEventEngine.hpp"

/* CTextMsgHandler.cpp */

/* One message on the screen (0x24 bytes, allocated with the game's new, zeroed). */
namespace game {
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
}

/* A std::vector<SGameMessage *> (VC6 layout of msvc6::Vector: allocator byte, first, last, end) */
namespace game {
struct SMessageVector : msvc6::Vector<SGameMessage *> {
    static SMessageVector &Instance() { return GAME_VAR(SMessageVector, 0x007D20D0); } /* the queue at 0x7D20D0 */
};
}

/* The message line of the game screen (RTTI CTextMsgHandler, vtable 0x5F4F04, the event handler is its
   slot 0). The queue is a global (vector at 0x7D20D0, at most *0x65DCA0 messages); the functions around
   it are free functions of the original, kept here as static members. Their names are guesses. */
namespace game {
class CTextMsgHandler {
public:
    static const char *GetKey(unsigned textId);                       /* 0x4f3200: the config key name of a text id */
    static bool Classify(const char *key, int *cls);                  /* 0x4f6110: shown for this classification? */
    static unsigned LowestFlag(unsigned v);                           /* 0x4f6730 */
    static int  PlayerClass(int player);                              /* 0x4f6660 */
    static bool IsDuplicate(const SGameMessage *m);                   /* 0x4f66d0 */
    static void Add(SGameMessage *m);                                 /* 0x4f5850: queue it (dropping the oldest at the limit) */
    static bool ShowChat(const char *text, int player);               /* 0x4f5a80 (the second argument is the sender) */
    static bool ShowText(const char *text, int player, int x, int y, int force); /* 0x4f5b10 */
    static bool ShowMessage(int textId, int player, int force);       /* 0x4f5bb0 */
    static bool ShowMessageFmt(int textId, int param, char reclassify, char force, ...); /* 0x4f5c40 */
    static bool ShowMessageAtFmt(int textId, unsigned flags, int x, int y, char reclassify, char force, ...); /* 0x4f5d40 */
    static bool ShowMessageAt(int textId, int param, int x, int y);   /* 0x4f5e80 */
    static bool ShowPlayerMessage(int textId, int param);             /* 0x4f5f40 */
    static void Age();                                                /* 0x4f5fe0: every 20th tick */
    static void Clear();                                              /* 0x4f60a0 */
    static void ActivateLast();                                       /* 0x4f6240 */
    static void Activate(int index);                                  /* 0x4f6290: read the index-th unread one */
    static void SetMaxMessages(unsigned n);                           /* 0x4f63b0 */
    static void PurgeUnclassified();                                  /* 0x4f6470 */
    static void Refresh(int force, int byte2);                        /* 0x4f6530: send the list to the GUI */
    static bool CC_STDCALL HandleEvent(void *unused, engine::CEvn_Event *ev); /* 0x4f61c0 (vtable slot 0) */
};
}

#endif
