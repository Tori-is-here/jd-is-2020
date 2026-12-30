#ifndef ENGINE_SORT_H
#define ENGINE_SORT_H

#include "EngineTypes.h"
#include "math.h"

namespace engine {

// Sorting of the engine itself: quick sort that changes to heap sort if it goes
// too deep, with insertion sort for the short parts at the end. The names are
// guesses

enum { c_sortThreshold = 16 };

struct RandomAccessTag {};

template <class I>
inline void AddDistance(I first, I last, s32& count, RandomAccessTag)
{
    count += last - first;
}

template <class I>
inline s32 GetDistance(I first, I last)
{
    s32 count = 0;
    RandomAccessTag tag;
    AddDistance(first, last, count, tag);
    return count;
}

template <class I, class T, class C>
void PushHeap(I first, s32 hole, s32 top, T value, C isLess)
{
    s32 parent = (hole - 1) / 2;
    while (hole > top && isLess(*(first + parent), value))
    {
        *(first + hole) = *(first + parent);
        hole = parent;
        parent = (hole - 1) / 2;
    }
    *(first + hole) = value;
}

template <class I, class T, class C>
void AdjustHeap(I first, s32 hole, s32 count, T value, C isLess)
{
    s32 top = hole;
    s32 child = 2 * hole + 2;
    while (child < count)
    {
        if (isLess(*(first + child), *(first + (child - 1))))
            --child;
        *(first + hole) = *(first + child);
        hole = child;
        child = 2 * child + 2;
    }
    if (child == count)
    {
        *(first + hole) = *(first + (count - 1));
        hole = count - 1;
    }
    PushHeap(first, hole, top, value, isLess);
}

template <class I, class C>
void MakeHeap(I first, I last, C isLess)
{
    s32 count = GetDistance(first, last);
    s32 parent = count / 2;
    while (parent > 0)
    {
        --parent;
        AdjustHeap(first, parent, count, *(first + parent), isLess);
    }
}

template <class I, class C>
void SortHeap(I first, I last, C isLess)
{
    while (last - first > 1)
    {
        typename I::Value value = *(last - 1);
        *(last - 1) = *first;
        AdjustHeap(first, 0, (last - first) - 1, value, isLess);
        --last;
    }
}

template <class I, class C>
void HeapSort(I first, I last, C isLess)
{
    MakeHeap(first, last, isLess);
    SortHeap(first, last, isLess);
}

template <class T, class C>
inline const T& GetMedian(const T& a, const T& b, const T& c, C isLess)
{
    if (isLess(a, b))
        return isLess(b, c) ? b : (isLess(a, c) ? c : a);
    else
        return isLess(a, c) ? a : (isLess(b, c) ? c : b);
}

template <class I, class T, class C>
I Partition(I first, I last, const T& pivot, C isLess)
{
    while (true)
    {
        while (isLess(*first, pivot))
            ++first;
        --last;
        while (isLess(pivot, *last))
            --last;
        if (!(first < last))
            return first;
        T x = *first;
        *first = *last;
        *last = x;
        ++first;
    }
}

template <class I, class C>
void QuickSort(I first, I last, s32 depth, C isLess)
{
    while (GetDistance(first, last) > c_sortThreshold)
    {
        if (depth == 0)
        {
            HeapSort(first, last, isLess);
            return;
        }
        --depth;
        typename I::Value pivot = GetMedian(*first, *(first + GetDistance(first, last) / 2), *(last - 1), isLess);
        I middle(Partition(first, last, pivot, isLess));
        QuickSort(middle, last, depth, isLess);
        last = middle;
    }
}

// There is an element that isn't greater before the last one
template <class I, class T, class C>
void InsertUnguarded(I last, const T& value, C isLess)
{
    I previous = last;
    --previous;
    while (isLess(value, *previous))
    {
        *last = *previous;
        last = previous;
        --previous;
    }
    *last = value;
}

template <class I, class C>
void InsertionSort(I first, I last, C isLess)
{
    if (first == last)
        return;
    for (I i = first + 1; i != last; ++i)
    {
        typename I::Value value = *i;
        if (isLess(value, *first))
        {
            I from = i;
            I to = i + 1;
            for (s32 count = i - first; count > 0; --count)
                *--to = *--from;
            *first = value;
        }
        else
        {
            I to = i;
            I previous = i - 1;
            while (isLess(value, *previous))
            {
                *to = *previous;
                to = previous;
                --previous;
            }
            *to = value;
        }
    }
}

template <class I, class C>
void InsertAllUnguarded(I first, I last, C isLess)
{
    for (; first != last; ++first)
    {
        typename I::Value value = *first;
        InsertUnguarded(first, value, isLess);
    }
}

template <class I, class C>
void FinishSort(I first, I last, C isLess)
{
    if (GetDistance(first, last) > c_sortThreshold)
    {
        InsertionSort(first, first + c_sortThreshold, isLess);
        InsertAllUnguarded(first + c_sortThreshold, last, isLess);
    }
    else
        InsertionSort(first, last, isLess);
}

inline f32 GetLog2(f32 x)
{
    f32 a = log(x);
    f32 b = log(2.0);
    return a / b;
}

template <class I, class C>
void Sort(I first, I last, C isLess)
{
    if (first != last)
    {
        QuickSort(first, last, u32(2.0f * GetLog2(GetDistance(first, last))), isLess);
        FinishSort(first, last, isLess);
    }
}

}  // namespace engine

#endif  // ENGINE_SORT_H
