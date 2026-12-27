#ifndef VIDEODECODER_FOREACH_H
#define VIDEODECODER_FOREACH_H

#include <algorithm>

namespace videodecoder {

template <class C, class F>
inline F ForEach(C& container, F f)
{
    return std::for_each(container.begin(), container.end(), f);
}

template <class C>
inline void Reserve(C& container, unsigned int count)
{
    container.reserve(count);
}

}  // namespace videodecoder

#endif
