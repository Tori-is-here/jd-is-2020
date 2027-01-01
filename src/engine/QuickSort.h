#ifndef ENGINE_QUICK_SORT_H
#define ENGINE_QUICK_SORT_H

#include "EngineTypes.h"

namespace engine {

// Another way to sort, written from the code of the game. It takes the middle one
// of three elements as the pivot, and a counter changes which ones these are.
// Short parts are sorted by selection. The names are guesses

enum {
    c_selectionThreshold = 20,
    c_pivotOffsets = 5
};

// A reference to T, also if T is one already
template <class T>
struct AsReference {
    typedef T& Type;
};
template <class T>
struct AsReference<T&> {
    typedef T& Type;
};

template <class T>
inline void SwapValues(T& a, T& b)
{
    T x(a);
    a = b;
    b = x;
}

template <class I, class C>
inline I FindSmallest(I first, I last, C isLess)
{
    I smallest = first;
    if (first != last)
    {
        for (++first; first != last; ++first)
        {
            if (isLess(*first, *smallest))
                smallest = first;
        }
    }
    return smallest;
}

template <class I, class C>
void SelectionSort(I first, I last, C isLess)
{
    if (first == last)
        return;
    I end = last;
    --end;
    for (; first != end; ++first)
    {
        I smallest = FindSmallest<I, C>(first, last, isLess);
        if (smallest != first)
            SwapValues(*smallest, *first);
    }
}

// Puts the middle one of three elements into the last one of them
template <class I, class C>
void MoveMedian(I a, I b, I c, C isLess)
{
    bool isAFirst = !isLess(*c, *a);
    bool isBFirst = isLess(*b, *c) == 0;
    if (isAFirst && isBFirst)
        return;
    if (!isAFirst && !isBFirst)
    {
        SwapValues(*a, *b);
        return;
    }
    if (isLess(*b, *a) != 0)
        SwapValues(*a, *b);
    if (isAFirst)
        SwapValues(*b, *c);
    else
        SwapValues(*a, *c);
}

template <class I, class C>
void QuickSortRange(I first, I last, C isLess)
{
    typedef typename AsReference<C>::Type Less;

    while (true)
    {
        s32 count = last - first;
        if (count <= 1)
            return;
        if (count <= c_selectionThreshold)
        {
            SelectionSort<I, Less>(first, last, isLess);
            return;
        }

        static s32 s_offset = 1 - c_pivotOffsets;
        I a = first;
        a += count / 4 + s_offset % c_pivotOffsets;
        ++s_offset;
        if (s_offset >= c_pivotOffsets)
            s_offset = 1 - c_pivotOffsets;
        s32 threeQuarters = 3 * count / 4;
        s32 index = threeQuarters + s_offset % c_pivotOffsets;
        ++s_offset;
        I b = first + index;
        if (s_offset >= c_pivotOffsets)
            s_offset = 1 - c_pivotOffsets;
        I pivot = last - 1;
        MoveMedian<I, Less>(a, b, pivot, isLess);

        I i = first;
        I j = pivot;
        while (isLess(*i, *pivot))
            ++i;
        while (true)
        {
            --j;
            if (i == j)
                break;
            if (isLess(*j, *pivot))
                break;
        }
        if (i < j)
        {
            SwapValues(*i, *j);
            ++i;
            while (true)
            {
                while (isLess(*i, *pivot))
                    ++i;
                do
                    --j;
                while (!isLess(*j, *pivot));
                if (i >= j)
                    break;
                SwapValues(*i, *j);
                ++i;
            }
        }

        if (i == first)
        {
            // Nothing is less than the pivot, so leave out all that are equal
            SwapValues(*i, *pivot);
            ++i;
            j = last - 1;
            if (!isLess(*first, *j))
            {
                // while (i != last && !isLess(*first, *i)) is compiled in another way
                goto check;
                do
                {
                    ++i;
                check:
                    if (i == last)
                        break;
                } while (isLess(*first, *i) == 0);
                if (i < j)
                    SwapValues(*i, *j);
            }
            if (i < j)
            {
                while (true)
                {
                    while (!isLess(*first, *i))
                        ++i;
                    do
                        --j;
                    while (isLess(*first, *j) != 0);
                    if (i >= j)
                        break;
                    SwapValues(*i, *j);
                    ++i;
                }
            }
            first = i;
        }
        else if (i - first < last - i)
        {
            QuickSortRange<I, Less>(first, i, isLess);
            first = i;
        }
        else
        {
            QuickSortRange<I, Less>(i, last, isLess);
            last = i;
        }
    }
}

}  // namespace engine

#endif  // ENGINE_QUICK_SORT_H
