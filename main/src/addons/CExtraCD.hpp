/* addons/CExtraCD.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CEXTRACD_HPP
#define S4R_CEXTRACD_HPP

#include "msvc6.h"
#include "addons/IExtraCD.hpp"

/* CExtraCD.cpp: the base of the add-ons; each add-on has its own header */
namespace addons {
class CExtraCD : public IExtraCD {
public:
    CExtraCD() : m_guiSet(NULL), m_checked(false), m_available(false) {}
    ~CExtraCD() override;
    /* 0x4e3e90 (slot 0 of the original vtable 0x5dc2e0; thiscall, one stack argument; ret 4): the CExtraCD body (0x4e3eb0),
     * then game_delete when bit 0 of flags is set; returns this */
    void *DeletingDestructor(uint8_t flags);
    void Reset() override;                         /* 0x4e3f30 */
    bool IsAvailable() override;                   /* 0x4e43d0 */
    void ShowMainScreen(int a, int b) override;    /* 0x4e43f0 */
    void LoadGuiSet(const char *guiSetFile);       /* 0x4e4180: replaces m_guiSet with the file's contents */

    void *m_guiSet;    /* +4: GUI set with the add-on's start screens, loaded on first use */
    bool  m_checked;   /* +8: IsAvailable() result is cached */
    bool  m_available; /* +9 */

protected:
    /* shared body of the Detect() functions; alsoNeeded: one more file that must exist, or NULL */
    static bool DetectExtra(const char *const *files, const char *name, const char *alsoNeeded = nullptr);
    void ShowStartScreenOf(const char *guiSetFile, int screen, bool onlyIfNotShown, bool alwaysLoad, int a, int b);
};
}

/* 0x4e4150: true if every file of the NULL-terminated list exists (through the game's file system) */
bool CC_CDECL S4R_AllFilesExist(const char *const *files);

/* hook entry points on the original members (CExtraCD.cpp) */
bool CC_THISCALL S4R_ExtraCD_IsAvailable(addons::CExtraCD *self);                      /* 0x4e43d0 */
void CC_THISCALL S4R_ExtraCD_ShowMainScreen(addons::CExtraCD *self, int a, int b);      /* 0x4e43f0 */
void CC_THISCALL S4R_ExtraCD_LoadGuiSet(addons::CExtraCD *self, const char *guiSetFile); /* 0x4e4180, ret 4 */
void CC_THISCALL S4R_ExtraCD_Destructor(addons::CExtraCD *self);                       /* 0x4e3eb0, ret */
void CC_THISCALL S4R_ExtraCD_Construct(addons::CExtraCD *self);                        /* 0x4e3e70, ret 0 (constructor) */
void *CC_THISCALL S4R_ExtraCD_DeletingDestructor(addons::CExtraCD *self, uint8_t flags); /* 0x4e3e90, ret 4 */

#endif
