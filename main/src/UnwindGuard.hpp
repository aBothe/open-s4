// UnwindGuard.hpp - one unwind action of the original's C++ exception frames: a callable that runs when the scope is
// left, unless it was dismissed. The build has C++ exceptions on, so it also runs when a throw passes through.
//
//     msvc6::UnwindGuard onThrow([&] { operator_delete(node); });     // frees a half-built object
//     node = Construct(node);
//     onThrow.Dismiss();                                             // success: keep it
//
// Without Dismiss it is a local's destructor: it runs after the scope and when a throw leaves it.
// A catch block of the original is a plain try / catch, or CATCH_ALL_TRY / CATCH_TYPE_TRY (msvc6.h) as older code does.
#pragma once

namespace msvc6 {

template <class Action>
class UnwindGuard {
public:
    explicit UnwindGuard(Action action) : m_action(action) {}
    ~UnwindGuard() noexcept(false)
    {
        if (m_armed)
            m_action();
    }
    UnwindGuard(const UnwindGuard &)            = delete;
    UnwindGuard &operator=(const UnwindGuard &) = delete;
    void Dismiss() { m_armed = false; }

private:
    Action m_action;
    bool   m_armed = true;
};

} // namespace msvc6
