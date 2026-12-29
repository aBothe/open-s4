/*
 * ios_base.hpp - the type a catch clause names to catch a stream failure of MSVCP60. The runtime matches a thrown object by its
 * decorated name, ".?AVfailure@ios_base@std@@", so the namespace and the class names have to stay.
 */
#ifndef S4R_THROWN_IOS_BASE_HPP
#define S4R_THROWN_IOS_BASE_HPP

namespace std {
class ios_base {
public:
    class failure {};
};
} /* namespace std */

#endif
