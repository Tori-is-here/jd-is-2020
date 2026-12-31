#ifndef ENGINE_QUEUE_H
#define ENGINE_QUEUE_H

#include "Vector.h"

namespace engine {

// Elements are added at the end and taken away from the start. The memory is
// used as a ring
template <class T>
class Queue {
public:
    class Iterator {
    public:
        Iterator(Queue* queue, u32 i) : m_queue(queue), m_i(i) {}

        T& operator*() const { return m_queue->m_data[GetIndex()]; }
        bool operator==(const Iterator& x) const { return GetIndex() == x.GetIndex(); }
        bool operator!=(const Iterator& x) const { return GetIndex() != x.GetIndex(); }
        Iterator& operator++()
        {
            ++m_i;
            return *this;
        }
        u32 GetIndex() const { return m_queue->Wrap(m_i); }

        Queue* m_queue;
        u32 m_i;
    };

    Queue() : m_first(0), m_last(0), m_data(NULL), m_capacity(0) {}
    ~Queue()
    {
        if (m_data)
        {
            u32 last = m_first + size();
            for (u32 i = m_first; i < last; ++i)
                Destroy(&m_data[Wrap(i)]);
            Free(m_data);
        }
        m_first = 0;
        m_last = 0;
        m_data = NULL;
        m_capacity = 0;
    }

    Iterator begin() { return Iterator(this, m_first); }
    Iterator end() { return Iterator(this, m_last); }

    u32 size() const
    {
        if (m_first <= m_last)
            return m_last - m_first;
        return m_last + (m_capacity - m_first);
    }

    void push_back(const T& x)
    {
        u32 needed = size() + 2;
        u32 last = m_first + size();
        if (m_capacity < needed)
        {
            needed += needed / 2;
            T* data = static_cast<T*>(Allocate(needed * sizeof(T), 1));
            if (m_data)
            {
                for (u32 i = m_first; i < last; ++i)
                {
                    Construct(&data[i % needed], m_data[Wrap(i)]);
                    Destroy(&m_data[Wrap(i)]);
                }
                Free(m_data);
            }
            m_data = data;
            m_capacity = needed;
            m_last = Wrap(last);
        }
        Construct(&m_data[m_last], x);
        m_last = Wrap(m_last + 1);
    }

    // Removes count elements, or those until the end
    void erase(Iterator i, u32 count)
    {
        if (i == end())
            return;
        u32 first = Wrap(i.m_i);
        if (first == m_first)
        {
            while (i != end() && count--)
            {
                Destroy(&m_data[m_first]);
                m_first = Wrap(m_first + 1);
                ++i;
            }
        }
        else
        {
            u32 removed;
            u32 last = first;
            u32 left = count;
            for (; i != end() && left; ++i)
            {
                last = GetNext(last);
                --left;
            }
            removed = count - left;
            for (u32 j = first; j != last; j = GetNext(j))
                Destroy(&m_data[j]);
            if (last != m_last)
            {
                for (; m_last != GetNext(first); ++first)
                    Construct(&m_data[Wrap(first)], m_data[Wrap(removed + first)]);
            }
            m_last = Wrap(m_capacity + m_last - removed);
        }
    }

private:
    u32 Wrap(u32 i) const { return m_capacity ? (i + m_capacity) % m_capacity : 0; }
    u32 GetNext(u32 i) const { return m_capacity ? (i + m_capacity + 1) % m_capacity : 0; }

    u32 m_first;
    u32 m_last;
    T* m_data;
    u32 m_capacity;
    u32 m_unk10;  // never used
};

}  // namespace engine

#endif  // ENGINE_QUEUE_H
