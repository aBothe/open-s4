/* game/CTextMsgHandler.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CTEXTMSGHANDLER_HPP
#define S4R_CTEXTMSGHANDLER_HPP

#include "engine/IEngineEventHandler.hpp"
#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/IEventEngine.hpp"
#include "game/SGameMessage.hpp"

/* CTextMsgHandler.cpp */

/* The message line of the game screen (RTTI CTextMsgHandler, vtable 0x5F4F04, the event handler is its
   slot 0). The queue is a global (vector at 0x7D20D0, at most *0x65DCA0 messages); the functions around
   it are free functions of the original, kept here as static members. Their names are guesses. */
/* hook thunk of game::CTextMsgHandler::SetVtableOnly (0x004F5810) */
void CC_CDECL S4R_CTextMsgHandler_SetVtableOnly();
/* hook thunk of game::CTextMsgHandler::RegisterEventHandle (0x004F5820) */
bool CC_CDECL S4R_CTextMsgHandler_RegisterEventHandle();
/* hook thunk of game::CTextMsgHandler::TextIdByKey (0x004F3230, cdecl, one argument; ret 0) */
int CC_CDECL S4R_CTextMsgHandler_TextIdByKey(const char *name);
/* hook thunk of game::CTextMsgHandler::HandleEvent (0x004F61C0, stdcall, the object and the event; ret 8) */
bool CC_STDCALL S4R_CTextMsgHandler_HandleEvent(void *self, engine::CEvn_Event *ev);

namespace game {
/* The message line's event handler (RTTI CTextMsgHandler, vtable slot 0 = HandleEvent). The object is the global at
   Globals().object; it holds only the vptr (4 bytes). The rest of the class is static: the message line functions. */
class CTextMsgHandler final : public engine::IEngineEventHandler {
public:
    /* vtable slot 0, stdcall with the object as the first stack argument, ret 8 (0x4F61C0) */
    uint8_t CC_STDCALL HandleEvent(engine::CEvn_Event &event) override;
    /* the global object, the visible messages and the tick count (0x7D20E0 to 0x7D272B); the owner is not named */
    struct State {
        uint32_t object[2];
        int      messages[0x190];
        int      tickCount;
    };
    static State &Globals() { static State state{}; return state; }
    /* the object of the handler at Globals().object (constructed by SetVtableOnly) */
    static CTextMsgHandler &Instance() { return *reinterpret_cast<CTextMsgHandler *>(Globals().object); }
    /* the maximum number of visible messages (0x65DCA0) */
    static unsigned &MaxMessages() { static unsigned value = 50; return value; }
    /* the shown time, halved into the message's timer (0x7D20C8) */
    static int &MsgDuration() { return ::config::ConfigVariables::Value(::config::ConfigVariable::MSG_DISPLAYTIMES_DefaultMessageTimeOut); }
    /* counts the ticks until Age (every 20th) (0x7D2728) */
    static int &MsgTickCount() { return Globals().tickCount; }
    /* {text pointer, classification} per visible message (0x7D20E8) */
    static int *MsgArray() { return Globals().messages; }
    /* the config section of the classification: "WARNINGMSG_CLASSIFICATION" (0x65DE70) */
    static const char *CfgSection() { return "WARNINGMSG_CLASSIFICATION"; }
    /* the config key name per text id (the {name, next id} records at 0x5EABD4) */
    static constexpr unsigned KEY_COUNT = 0xEFC;
    static const char *const *KeyTable();

    /* 0x004F5810 (cdecl, no arguments; ret 0): constructs the handler in place at the global object (the name is the
       original's; the body is the constructor, which stores the vptr and nothing else) */
    static void SetVtableOnly();
    /* 0x4F5820 (cdecl, no arguments; returns al): registers the global object as an event handle of the event engine */
    static bool RegisterEventHandle();
    static const char *GetKey(unsigned textId);                       /* 0x4f3200: the config key name of a text id */
    /* 0x4f3230 (cdecl, one argument: the key name; ret 0): the text id whose key equals the name, -1 when there is none */
    static int  TextIdByKey(const char *name);
    static bool Classify(const char *key, int *cls);                  /* 0x4f6110: shown for this classification? */
    static unsigned LowestFlag(unsigned v);                           /* 0x4f6730 */
    static int  PlayerClass(int player);                              /* 0x4f6660 */
    static bool IsDuplicate(const SGameMessage *m);                   /* 0x4f66d0 */
    static void Add(SGameMessage *m);                                 /* 0x4f5850: queue it (dropping the oldest at the limit) */
    static bool ShowChat(const char *text, int player);               /* 0x4f5a80 (the second argument is the sender) */
    static bool ShowText(const char *text, int player, int x, int y, int force); /* 0x4f5b10 */
    static bool ShowMessage(int textId, int player, int force);       /* 0x4f5bb0 */
    static bool ShowMessageFmt(int textId, int param, char reclassify, int force, ...); /* 0x4f5c40 */
    static bool ShowMessageAtFmt(int textId, unsigned flags, int x, int y, char reclassify, int force, ...); /* 0x4f5d40 */
    static bool ShowMessageAt(int textId, int param, int x, int y);   /* 0x4f5e80 */
    static bool ShowPlayerMessage(int textId, int param);             /* 0x4f5f40 */
    static void Age();                                                /* 0x4f5fe0: every 20th tick */
    static void Clear();                                              /* 0x4f60a0 */
    static void ActivateLast();                                       /* 0x4f6240 */
    static void Activate(int index);                                  /* 0x4f6290: read the index-th unread one */
    static void SetMaxMessages(unsigned n);                           /* 0x4f63b0 */
    static void PurgeUnclassified();                                  /* 0x4f6470 */
    static void Refresh(int force, int lParamHighByte);                        /* 0x4f6530: send the list to the GUI */
};

static_assert(sizeof(CTextMsgHandler) == 4, "CTextMsgHandler is the vptr only");
}

#endif
