/* game/simulation/INotifyFilter.hpp - the filter of a notification (RTTI INotifyFilter): the notified side asks slot 0 whether
   an object takes part. */
#ifndef S4R_INOTIFYFILTER_HPP
#define S4R_INOTIFYFILTER_HPP

namespace game::simulation {

class ObjectBase;

class INotifyFilter {
public:
    virtual int Filter(const ObjectBase *object) = 0; /* slot 0 (thiscall, ret 4) */
};

}

#endif
