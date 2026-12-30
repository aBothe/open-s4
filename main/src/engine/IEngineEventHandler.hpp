/* engine/IEngineEventHandler.hpp - what the event engine calls: virtual slot 0 of every registered handler object
 * (CSystemEventHandler, CGuiEventHandler, CTextMsgHandler, CTutorial). Stdcall: the handler and the event are both on the
 * stack. The answer in al is nonzero when the event is consumed. */
#ifndef S4R_IENGINEEVENTHANDLER_HPP
#define S4R_IENGINEEVENTHANDLER_HPP

#include "msvc6.h"

namespace engine {

struct CEvn_Event;

class IEngineEventHandler {
public:
    virtual uint8_t CC_STDCALL HandleEvent(CEvn_Event &event) = 0;
};

} // namespace engine

#endif
