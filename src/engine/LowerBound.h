#ifndef ENGINE_LOWER_BOUND_H
#define ENGINE_LOWER_BOUND_H

#include "EngineTypes.h"

namespace engine {

template <class I>
inline s32 GetDistance(I first, I last) { return last - first; }

// The first element that isn't less than the value
template <class I, class T, class C>
I FindLowerBound(I first, I last, const T& value, C isLess) NEVER_INLINE;

template <class I, class T, class C>
I FindLowerBound(I first, I last, const T& value, C isLess)
{
    s32 count = GetDistance(first, last);
    while (count > 0)
    {
        s32 half = count / 2;
        I middle = first + half;
        if (isLess(*middle, value))
        {
            first = ++middle;
            count -= half + 1;
        }
        else
            count = half;
    }
    return first;
}

template <class I, class T, class C>
inline I LowerBound(I first, I last, const T& value, C isLess) { return FindLowerBound(first, last, value, isLess); }

}  // namespace engine

#endif  // ENGINE_LOWER_BOUND_H
