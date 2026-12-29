/**
 * @file CTextMsgHandler.cpp
 * @brief CTextMsgHandler
 * @details
 *   the message line of the game screen (CTextMsgHandler, 0x4F5850-0x4F6730)
 *   The message queue is a global vector at 0x7D20D0. Seed traces identical; a quick save shows the same message icon as the original.
 *   Not exercised: the texts in a screenshot, timers running out.
 */

/*
 * CTextMsgHandler.cpp - the message line of the game screen (CTextMsgHandler, 0x4F5850-0x4F6730)
 *
 * Messages (SGameMessage) are queued in a global vector; every change sends the visible ones to the GUI
 * (Refresh, event 0x267 / 0x268 / 0x279 / 0x27A with the texts and classifications in an array at
 * 0x7D20E8). Their timers run down every 20th tick (HandleEvent, event 0x15).
 */
#include "game/MiniMapPaletteState.hpp"
#include "s4.h"
#include "resources/CTextManager.hpp"
#include "config/CConfigManager.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CTextMsgHandler.hpp"

/* 0x004F5810 (cdecl, no arguments; ret 0): constructs the handler in place at the global object: the vptr only */
void game::CTextMsgHandler::SetVtableOnly()
{
    new (static_cast<void *>(game::CTextMsgHandler::Globals().object)) game::CTextMsgHandler();
}

void CC_CDECL S4R_CTextMsgHandler_SetVtableOnly()
{
    game::CTextMsgHandler::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
#include "game/SMessageVector.hpp"
#include "game/SGameMessage.hpp"
#include "msvc6_crt.h"
using config::CConfigManager;
using engine::CEvn_Event;
using engine::IEventEngine;
using game::SMessageVector;
using game::CTextMsgHandler;
using game::SGameMessage;


static_assert(sizeof(SGameMessage) == 0x24, "SGameMessage layout");

static unsigned VecSize() { return SMessageVector::Instance().Size(); }

static void FreeText(SGameMessage *m)
{
    if (m->text) {
        operator delete(m->text);
        m->text = NULL;
    }
}

/* free a message with its text */
static void FreeMessage(SGameMessage *m)
{
    FreeText(m);
    operator delete(m);
}

static void EraseAt(SGameMessage **it)
{
    for (SGameMessage **p = it + 1; p != SMessageVector::Instance().last; p++)
        p[-1] = *p;
    SMessageVector::Instance().last--;
}

/* a new zeroed message with the timer of a message line message */
static SGameMessage *NewMessage(int textId, int param)
{
    SGameMessage *m = (SGameMessage *)operator new(sizeof(SGameMessage));
    __builtin_memset(m, 0, sizeof *m);
    m->textId = textId;
    m->param  = param;
    return m;
}

static int HalfDuration()
{
    int d = CTextMsgHandler::MsgDuration();
    return (d - (d >> 31)) >> 1;
}

static char *CopyString(const char *s)
{
    size_t n = 0;
    while (s[n])
        n++;
    char *copy = (char *)operator new(n + 1);
    for (size_t i = 0; i <= n; i++)
        copy[i] = s[i];
    return copy;
}

/* the formatted text of a message (the buffer is 0x200 bytes, terminated when it overflowed) */
static char *FormatText(const char *fmt, va_list ap)
{
    char *buf = (char *)operator new(0x200);
    if (crt_vsnprintf(buf, 0x200, fmt, ap) < 0)
        buf[0x1FF] = 0;
    return buf;
}

const char *const *CTextMsgHandler::KeyTable()
{
    static const char *const keys[KEY_COUNT] = {
#include "game/CTextMsgKeys.inc"
    };
    return keys;
}

/* 0x4F3200 */
const char *CTextMsgHandler::GetKey(unsigned textId)
{
    if (textId >= KEY_COUNT)
        return "<INVALID>"; /* "<INVALID>" */
    return KeyTable()[textId];
}

/* 0x4F3230 (cdecl, one argument: the key name; ret 0; returns the text id of the first key equal to the name, else -1). The
   listing compares the name with each key of KeyTable() (the 0xEFC records of GetKey) byte by byte; the original's two loops
   (the first 0x77E records, then the rest) are one search, and the id found is the record's index (the dword before the key,
   which equals the index in all 0xEFC records). A NULL or empty name gives -1 at once. */
int CTextMsgHandler::TextIdByKey(const char *name)
{
    if (name == nullptr || *name == '\0')
        return -1;
    for (unsigned id = 0; id < KEY_COUNT; id++) {
        const char *a = name;
        const char *b = GetKey(id);
        while (*a != '\0' && *a == *b) {
            a++;
            b++;
        }
        if (*a == *b)
            return static_cast<int>(id);
    }
    return -1;
}

int CC_CDECL S4R_CTextMsgHandler_TextIdByKey(const char *name)
{
    const int result = CTextMsgHandler::TextIdByKey(name);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4F6730: the lowest byte of v that is set, as a flag */
unsigned CTextMsgHandler::LowestFlag(unsigned v)
{
    if (v & 0xFF)
        return 1;
    if (v & 0xFF00)
        return 0x100;
    if (v & 0xFF0000)
        return 0x10000;
    return (v & 0xFF000000) ? 0x1000000 : 0;
}

/* 0x4F6110: the config section WARNINGMSG_CLASSIFICATION has a value per message key; its lowest set
   class selects the classification (out) and the message is shown when the class is in the switched-on mask.
   A value without one of the four class bits leaves *out as it was (the original callers pass an
   uninitialised / reused slot). */
bool CTextMsgHandler::Classify(const char *key, int *cls)
{
    CConfigManager *cfg = config::CConfigManager::Current();
    if (!((bool (CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(cfg, 11))(cfg, CfgSection(), key))
        return false;
    int v = cfg->GetInt(CfgSection(), key, 0);
    if (cls) {
        if ((v & 0x1000000) == 0x1000000)
            *cls = 0xA8;
        else if ((v & 0x10000) == 0x10000)
            *cls = 0xA6;
        else if ((v & 0x100) == 0x100)
            *cls = 0xA7;
        else if ((v & 1) == 1)
            *cls = 0xA5;
    }
    unsigned mask = ::config::CConfigManager::MsgLevelMask();
    if ((unsigned)v & mask) {
        if (mask & LowestFlag((unsigned)v))
            return true;
    }
    return false;
}

/* 0x4F6660: the classification of messages of a player (0x1F9 + player, 0xA5 above 7) */
int CTextMsgHandler::PlayerClass(int player)
{
    return (unsigned)player <= 7 ? 0x1F9 + player : 0xA5;
}

/* 0x4F66D0: an equal message (id, param, position) is queued already */
bool CTextMsgHandler::IsDuplicate(const SGameMessage *m)
{
    for (SGameMessage **it = SMessageVector::Instance().first; it != SMessageVector::Instance().last; it++) {
        const SGameMessage *q = *it;
        if (m->textId == q->textId && m->param == q->param && m->posX == q->posX && m->posY == q->posY)
            return true;
    }
    return false;
}

/* 0x4F5850 */
void CTextMsgHandler::Add(SGameMessage *m)
{
    if (VecSize() >= MaxMessages()) {
        FreeMessage(*SMessageVector::Instance().first);
        EraseAt(SMessageVector::Instance().first);
    }
    SMessageVector::Instance().PushBack(m);
    Refresh(0, 1);
}

/* 0x4F5A80 */
bool CTextMsgHandler::ShowChat(const char *text, int player)
{
    SGameMessage *m = NewMessage(0x2A7, player);
    m->cls   = PlayerClass(player);
    m->timer = -1;
    m->text  = CopyString(text);
    Add(m);
    Refresh(0, 1);
    return true;
}

/* 0x4F5B10 */
bool CTextMsgHandler::ShowText(const char *text, int player, int x, int y, int force)
{
    SGameMessage *m = NewMessage(0xEFC, player);
    m->cls   = PlayerClass(player);
    m->timer = -1;
    m->posX  = x;
    m->posY  = y;
    m->text  = CopyString(text);
    Add(m);
    Refresh(force, 1);
    return true;
}

/* 0x4F5BB0 */
bool CTextMsgHandler::ShowMessage(int textId, int param, int force)
{
    GetKey(textId);
    if (!resources::CTextManager::Current()->GetText(textId))
        return false;
    SGameMessage *m = NewMessage(textId, param);
    m->timer = HalfDuration();
    m->cls   = 0xA5;
    if (IsDuplicate(m) && (char)force == 0) {
        operator delete(m);
        return true;
    }
    Add(m);
    Refresh(force, 1);
    return true;
}

/* 0x4F5C40: textId's text is a printf format for the arguments that follow */
bool CTextMsgHandler::ShowMessageFmt(int textId, int param, char reclassify, int force, ...)
{
    int cls = 0xA5;
    if (force && !Classify(GetKey(textId), &cls))
        return false;
    const char *fmt = resources::CTextManager::Current()->GetText(textId);
    if (!fmt)
        return false;
    SGameMessage *m = NewMessage(textId, param);
    m->reclassify = reclassify;
    m->timer      = HalfDuration();
    m->cls        = cls;
    va_list ap;
    va_start(ap, force);
    m->text = FormatText(fmt, ap);
    va_end(ap);
    if (IsDuplicate(m) && force == 0) {
        operator delete(m); /* bug of the original kept: the text is not freed */
        return true;
    }
    Add(m);
    Refresh(force, 1);
    return true;
}

/* 0x4F5D40: flags bit 0x10000000: the message has no timer (stays until read) */
bool CTextMsgHandler::ShowMessageAtFmt(int textId, unsigned flags, int x, int y, char reclassify, int force, ...)
{
    bool stays = (flags & 0x10000000) != 0;
    flags &= ~0x10000000u;
    int cls = 0xA5;
    if (force && !Classify(GetKey(textId), &cls))
        return false;
    const char *fmt = resources::CTextManager::Current()->GetText(textId);
    if (!fmt)
        return false;
    SGameMessage *m = NewMessage(textId, (int)flags);
    m->timer      = stays ? -1 : HalfDuration();
    m->posX       = x;
    m->posY       = y;
    m->hasPos     = 1;
    m->reclassify = reclassify;
    m->cls        = cls;
    va_list ap;
    va_start(ap, force);
    m->text = FormatText(fmt, ap);
    va_end(ap);
    if (IsDuplicate(m) && force == 0) {
        operator delete(m); /* bug of the original kept: the text is not freed */
        return true;
    }
    Add(m);
    Refresh(force, 1);
    return true;
}

/* 0x4F5E80 */
bool CTextMsgHandler::ShowMessageAt(int textId, int param, int x, int y)
{
    /* the classification variable of the original is the (reused) slot of the first argument: it is the
       text id when Classify leaves it alone */
    int cls = textId;
    if (!Classify(GetKey(textId), &cls))
        return false;
    if (!resources::CTextManager::Current()->GetText(textId))
        return false;
    SGameMessage *m = NewMessage(textId, param);
    m->timer      = HalfDuration();
    m->posX       = x;
    m->posY       = y;
    m->hasPos     = 1;
    m->reclassify = 1;
    m->cls        = cls;
    if (IsDuplicate(m)) {
        operator delete(m);
        return true;
    }
    Add(m);
    Refresh(0, 1);
    return true;
}

/* 0x4F5F40 */
bool CTextMsgHandler::ShowPlayerMessage(int textId, int param)
{
    int cls = textId; /* see ShowMessageAt */
    if (!Classify(GetKey(textId), &cls))
        return false;
    if (!resources::CTextManager::Current()->GetText(textId))
        return false;
    SGameMessage *m = NewMessage(textId, param);
    m->timer      = HalfDuration();
    m->reclassify = 1;
    m->cls        = cls;
    if (IsDuplicate(m)) {
        operator delete(m);
        return true;
    }
    Add(m);
    Refresh(0, 1);
    return true;
}

/* 0x4F5FE0: count the timers down; the expired messages are removed */
void CTextMsgHandler::Age()
{
    bool visibleGone = false;
    SGameMessage **it = SMessageVector::Instance().first;
    while (it != SMessageVector::Instance().last) {
        SGameMessage *m = *it;
        if (m->timer > 0)
            m->timer--;
        if (m->timer == 0) {
            if (!m->hidden)
                visibleGone = true;
            FreeMessage(m);
            EraseAt(it);
        } else {
            it++;
        }
    }
    if (visibleGone)
        Refresh(0, 0);
}

/* 0x4F60A0 */
void CTextMsgHandler::Clear()
{
    while (SMessageVector::Instance().first && (VecSize() != 0)) {
        FreeMessage(*SMessageVector::Instance().first);
        EraseAt(SMessageVector::Instance().first);
    }
}

/* 0x4F6240: read the newest unread message */
void CTextMsgHandler::ActivateLast()
{
    if (!SMessageVector::Instance().first || VecSize() == 0)
        return;
    int n = (int)VecSize();
    int index = -1;
    for (SGameMessage **it = SMessageVector::Instance().first; n > 0; it++, n--)
        if (!(*it)->hidden)
            index++;
    if (index >= 0)
        Activate(index);
}

/* 0x4F6290: the index-th unread message: jump to its position and mark it read (unless it stays) */
void CTextMsgHandler::Activate(int index)
{
    int size = (int)VecSize();
    if (index >= size || index < 0 || size == 0)
        return;
    int seen = -1;
    for (int i = 0; i < size; i++) {
        SGameMessage *m = SMessageVector::Instance().first[i];
        if (!m->hidden)
            seen++;
        if (seen != index)
            continue;
        if (m->hasPos) {
            CEvn_Event ev(0x13, (unsigned)m->posY, (unsigned)m->posX);
            engine::IEventEngine::Current()->SendAMessage(ev);
        }
        if (m->timer != -1) {
            m->hidden = 1;
            Refresh(0, 0);
        }
        return;
    }
}

/* 0x4F63B0 */
void CTextMsgHandler::SetMaxMessages(unsigned n)
{
    if (MaxMessages() == n)
        return;
    MaxMessages() = n;
    if (VecSize() < n)
        return;
    SGameMessage **it = SMessageVector::Instance().first;
    if (it == SMessageVector::Instance().last)
        return;
    for (;;) {
        if (!SMessageVector::Instance().first)
            return;
        if (VecSize() <= MaxMessages())
            return;
        FreeMessage(*it);
        EraseAt(it);
        if (it == SMessageVector::Instance().last)
            return;
    }
}

/* 0x4F6470: drop the reclassifiable messages whose classification is no longer shown */
void CTextMsgHandler::PurgeUnclassified()
{
    bool removed = false;
    SGameMessage **it = SMessageVector::Instance().first;
    while (it != SMessageVector::Instance().last) {
        SGameMessage *m = *it;
        if (m->reclassify && !Classify(GetKey(m->textId), NULL)) {
            FreeMessage(m);
            EraseAt(it);
            removed = true;
        } else {
            it++;
        }
    }
    if (removed)
        Refresh(0, 0);
}

/* 0x4F6530: send the unread messages' texts and classifications to the GUI. The event type depends on the
   big-message setting / force, and on the newest message (0x8D5 and 0x2A7 have their own types). */
void CTextMsgHandler::Refresh(int force, int lParamHighByte)
{
    int count = 0;
    SGameMessage **last = SMessageVector::Instance().last;
    SGameMessage **cur  = last;
    for (SGameMessage **it = SMessageVector::Instance().first; it != SMessageVector::Instance().last; it++) {
        SGameMessage *m = *it;
        cur = it;
        if (!m->hidden) {
            const char *t = m->text ? m->text : resources::CTextManager::Current()->GetText(m->textId);
            MsgArray()[count * 2]     = (int)(intptr_t)t;
            MsgArray()[count * 2 + 1] = m->cls;
            count++;
        }
    }
    last = SMessageVector::Instance().last;
    unsigned type = (::config::CConfigManager::PopupAllMsgs() != 0 || (char)force != 0) ? engine::EvnEventType::kMessageLinePopup : engine::EvnEventType::kMessageLineRefresh;
    if (cur != last) {
        int id = (*cur)->textId;
        if (id == 0x8D5)
            type = 0x279;
        if (id == 0x2A7)
            type = 0x27A;
    }
    CEvn_Event ev(type, reinterpret_cast<uintptr_t>(MsgArray()), (((unsigned)lParamHighByte & 0xFF) << 16) | (unsigned)count);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x4F61C0 (stdcall, the object as the first stack argument, the event; ret 8; returns al) */
bool CC_STDCALL CTextMsgHandler::HandleEvent(CEvn_Event *ev)
{
    switch (ev->type) {
    case engine::EvnEventType::kMessageActivate:
        Activate((int)ev->wParam);
        return true;
    case engine::EvnEventType::kTick:
        if (++MsgTickCount() >= 0x14) {
            MsgTickCount() = 0;
            Age();
        }
        return false;
    case engine::EvnEventType::kMessageRefresh:
        Refresh(0, 0);
        return true;
    case engine::EvnEventType::kMessagePurgeUnclassified:
        PurgeUnclassified();
        return true;
    }
    return false;
}

/* hook thunk of 0x4F61C0 (the exe's slot 0 address): the object is the first stack argument; forwards to the member */
bool CC_STDCALL S4R_CTextMsgHandler_HandleEvent(void *self, engine::CEvn_Event *ev)
{
    const bool result = static_cast<game::CTextMsgHandler *>(self)->game::CTextMsgHandler::HandleEvent(ev);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4F0B70: switch the 11 message classes (0x5E8AFC in the original: indices into the class arrays) on or off by
   a bit mask: the class' flag is 1 when its bits at 0x7D1580 meet the mask. Entries mapped to 5 are left. */
void CC_CDECL S4R_ApplyClassMask(unsigned mask)
{
    static constexpr int classes[11] = {1, 22, 2, 4, 8, 10, 127, 16, 32, 64, 128};
    for (const int idx : classes) {
        int to  = ::game::MiniMapPaletteState::Instance().categories[idx];
        if (to == 5)
            continue;
        ::game::MiniMapPaletteState::Instance().layerSwitches[to] = (::game::MiniMapPaletteState::Instance().kinds[idx] & mask) ? 1 : 0;
    }
}

/* 0x4F5820 */
bool game::CTextMsgHandler::RegisterEventHandle()
{
    return engine::IEventEngine::Current()->RegisterHandle(static_cast<void *>(&Instance()));
}

bool CC_CDECL S4R_CTextMsgHandler_RegisterEventHandle()
{
    const bool result = game::CTextMsgHandler::RegisterEventHandle();
    S4R_NO_TAIL_JUMP();
    return result;
}
