#ifndef ENGINE_ATOMIC_H
#define ENGINE_ATOMIC_H

#include "EngineTypes.h"

namespace engine {

// For numbers that several threads use. The names are guesses

// Sets a number that another thread reads
inline void AtomicSet(volatile s32* x, s32 value)
{
    register volatile s32* p = x;
    register s32 old;
    register s32 next = value;
    asm
    {
    retry:
        lwarx old, 0, p
        stwcx. next, 0, p
        bne retry
    }
}

// Gives the number that it had before
inline u32 AtomicIncrement(volatile u32* x)
{
    register volatile u32* p = x;
    register u32 old;
    register u32 next;
    asm
    {
    retry:
        lwarx old, 0, p
        addi next, old, 1
        stwcx. next, 0, p
        bne- retry
    }
    return old;
}

inline s32 AtomicGet(volatile s32* x)
{
    register volatile s32* p = x;
    register s32 value;
    register s32 same = *x;
    asm
    {
    retry:
        lwarx value, 0, p
        stwcx. same, 0, p
        bne retry
    }
    return value;
}

// Memory for the sound
void* AllocateSound(u64 size, u32 unk);
void FreeSound(void* x);

class AtomicNumber {
public:
    AtomicNumber(s32 x);
    ~AtomicNumber();

    bbool IsSet() const { return Get() ? 1 : 0; }
    s32 Get() const { return AtomicGet(const_cast<volatile s32*>(&m_value)); }
    void Set(s32 x) { AtomicSet(&m_value, x); }
    u32 Increment() { return AtomicIncrement(reinterpret_cast<volatile u32*>(&m_value)); }

    volatile s32 m_value;
};

// Shows the last value that a thread has set to the others
template <class T>
class Publisher {
public:
    Publisher(u32 capacity, const T& x) : m_capacity(capacity), m_last(0), m_next(0), m_values(NULL)
    {
        m_values = static_cast<T*>(AllocateSound(capacity * sizeof(T), 0));
        Set(x);
    }
    ~Publisher() { FreeSound(m_values); }

    void Set(const T& x)
    {
        u32 i = m_next.Increment() % m_capacity;
        m_values[i] = x;
        m_last.Set(i);
    }
    T Get() const { return m_values[m_last.Get()]; }

private:
    u32 m_capacity;
    AtomicNumber m_last;
    AtomicNumber m_next;
    T* m_values;
};

// Passes values on to another thread
template <class T>
class AtomicQueue {
public:
    void Add(const T& x)
    {
        u32 i = m_end.Increment();
        m_start.Get();
        m_values[i % m_capacity] = x;
        m_isWritten[i % m_capacity].Set(1);
    }

private:
    u32 m_capacity;
    AtomicNumber m_start;
    AtomicNumber m_end;
    AtomicNumber* m_isWritten;
    T* m_values;
};

}  // namespace engine

#endif  // ENGINE_ATOMIC_H
