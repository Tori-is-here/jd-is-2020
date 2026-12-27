#ifndef VIDEODECODER_LLQUEUE_H
#define VIDEODECODER_LLQUEUE_H

#include "Log.h"

namespace videodecoder {

// These do nothing special on the Wii
template <class T>
struct Atomic {
    static void Barrier();
    static void Store(T* target, T value);
};

template <class T>
void Atomic<T>::Barrier()
{
}

template <class T>
void Atomic<T>::Store(T* target, T value)
{
    *target = value;
}

// A lock-less queue for one thread that pushes and one thread that pops. It has
// one more slot than it can hold, so that a full queue doesn't look empty.
template <class T, unsigned int N>
class LLQueue {
public:
    LLQueue() : m_head(0), m_tail(0) {}

    bool IsEmpty() const { return m_head == m_tail; }
    bool IsFull() const { return GetSize() == N; }

    unsigned int GetSize() const
    {
        unsigned int head = m_head;
        if (head < m_tail)
            head += N + 1;
        return head - m_tail;
    }




















































    void push(const T& item)
    {
        if (IsFull())
            DECODER_ERROR("Calling push on the full queue! This is an undefined operation and unexpected things will happen.");
        m_items[m_head] = item;
        Atomic<unsigned int>::Barrier();
        Atomic<unsigned int>::Store(&m_head, (m_head + 1) % (N + 1));
    }

    T pop()
    {
        if (IsEmpty())
            DECODER_ERROR("Calling pop on the empty queue! This is an undefined operation and unexpected things will happen.");
        const T item = m_items[m_tail];
        Atomic<unsigned int>::Barrier();
        Atomic<unsigned int>::Store(&m_tail, (m_tail + 1) % (N + 1));
        return item;
    }

private:
    T m_items[N + 1];
    unsigned int m_head;
    unsigned int m_tail;
};

}  // namespace videodecoder

#endif
