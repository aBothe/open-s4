/* addons/CExtraCD.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CEXTRACD_HPP
#define S4R_CEXTRACD_HPP

#include "msvc6.h"
#include "addons/IExtraCD.hpp"

/* the add-ons: CExtraCD and the class of each add-on (addons.cpp) */
class CExtraCD : public IExtraCD {
public:
    CExtraCD() : m_guiSet(NULL), m_checked(false), m_available(false) {}
    ~CExtraCD() override;
    void Reset() override;                         /* 0x4e3f30 */
    bool IsAvailable() override;                   /* 0x4e43d0 */
    void ShowMainScreen(int a, int b) override;    /* 0x4e43f0 */

    void *m_guiSet;    /* +4: GUI set with the add-on's start screens, loaded on first use */
    bool  m_checked;   /* +8: IsAvailable() result is cached */
    bool  m_available; /* +9 */

protected:
    void ShowStartScreenOf(const char *guiSetFile, int screen, bool onlyIfNotShown, bool alwaysLoad, int a, int b);
};

class CMissionCD : public CExtraCD {   /* Extra1: Mission CD */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e4480 */
    bool Detect() override;                      /* 0x4e4430 */
};
class CAddOn : public CExtraCD {       /* Extra2: Add-On (Trojans) */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e4520 */
    bool Detect() override;                      /* 0x4e44d0 */
};
class CMissionCD2 : public CExtraCD {  /* Extra3: Mission CD 2 ("Die Neue Welt") */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e45a0 */
    bool Detect() override;                      /* 0x4e4550 */
};
class CMissionCD3 : public CExtraCD {  /* Extra4: Mission CD 3 */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e4640 */
    bool Detect() override;                      /* 0x4e45f0 */
};

/* hook entry points on the original members (addons.cpp) */
bool CC_THISCALL S4R_ExtraCD_IsAvailable(CExtraCD *self);                      /* 0x4e43d0 */
void CC_THISCALL S4R_ExtraCD_ShowMainScreen(CExtraCD *self, int a, int b);      /* 0x4e43f0 */
bool CC_THISCALL S4R_MissionCD_Detect(CMissionCD *self);                        /* 0x4e4430 */
bool CC_THISCALL S4R_AddOn_Detect(CAddOn *self);                                /* 0x4e44d0 */
bool CC_THISCALL S4R_MissionCD2_Detect(CMissionCD2 *self);                      /* 0x4e4550 */
bool CC_THISCALL S4R_MissionCD3_Detect(CMissionCD3 *self);                      /* 0x4e45f0 */
void CC_THISCALL S4R_MissionCD_ShowStartScreen(CMissionCD *self, int a, int b);   /* 0x4e4480 */
void CC_THISCALL S4R_AddOn_ShowStartScreen(CAddOn *self, int a, int b);           /* 0x4e4520 */
void CC_THISCALL S4R_MissionCD2_ShowStartScreen(CMissionCD2 *self, int a, int b); /* 0x4e45a0 */
void CC_THISCALL S4R_MissionCD3_ShowStartScreen(CMissionCD3 *self, int a, int b); /* 0x4e4640 */

#endif
