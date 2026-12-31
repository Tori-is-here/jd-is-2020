#ifndef ENGINE_FUNCTION_H
#define ENGINE_FUNCTION_H

#include "EngineTypes.h"

namespace engine {

// Calls a member function of the objects that pointers point to
template <class R, class T>
struct MemberFunction {
    MemberFunction(R (T::*function)()) : m_function(function) {}
    R operator()(T* x) const { return (x->*m_function)(); }

    R (T::*m_function)();
};

// The same, for a function with a parameter
template <class R, class T, class A>
struct MemberFunction1 {
    MemberFunction1(R (T::*function)(A) const) : m_function(function) {}
    R operator()(const T* x, A a) const { return (x->*m_function)(a); }

    R (T::*m_function)(A) const;
};

template <class R, class T>
inline MemberFunction<R, T> CallMember(R (T::*function)()) { return MemberFunction<R, T>(function); }
template <class R, class T, class A>
inline MemberFunction1<R, T, A> CallMember(R (T::*function)(A) const) { return MemberFunction1<R, T, A>(function); }

// A function whose second argument is always the same
template <class F, class A>
struct BoundFunction {
    BoundFunction(const F& function, const A& argument) : m_function(function), m_argument(argument) {}
    template <class T>
    bbool operator()(const T& x) const { return m_function(x, m_argument); }

    F m_function;
    A m_argument;
};

template <class F, class A>
inline BoundFunction<F, A> BindArgument(const F& function, const A& argument) { return BoundFunction<F, A>(function, argument); }

// The first one for which the function is true, or last
template <class I, class F>
inline I FindFirst(I first, I last, F function)
{
    goto check;
next:
    ++first;
check:
    if (first == last)
        goto end;
    if (!function(*first))
        goto next;
end:
    return first;
}

template <class I, class F>
inline F ForEach(I first, I last, F function)
{
    for (; first != last; ++first)
        function(*first);
    return function;
}

}  // namespace engine

#endif  // ENGINE_FUNCTION_H
