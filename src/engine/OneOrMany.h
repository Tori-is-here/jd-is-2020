#ifndef ENGINE_ONE_OR_MANY_H
#define ENGINE_ONE_OR_MANY_H

#include "Vector.h"

namespace engine {

// A list that takes only a pointer itself. It points to the element if there is
// one, and to a vector if there are more. The name is a guess
template <class T>
class OneOrMany {
public:
    static const u32 c_notFound = u32(-1);

    OneOrMany() : m_data(0) {}
    ~OneOrMany()
    {
        delete GetOne();
        delete GetMany();
        m_data = 0;
    }

    u32 size() const
    {
        if (!IsMany())
            return !IsEmpty();
        return GetMany()->size();
    }
    const T& operator[](u32 i) const
    {
        if (IsOne())
        {
            if (i == 0)
                return *GetOne();
        }
        if (IsMany())
            return (*static_cast<const Vector<T>*>(GetMany()))[i];
        return *GetOne();
    }

    void push_back(const T& x)
    {
        if (IsEmpty())
            SetFirst(x);
        else if (IsOne())
        {
            MakeMany();
            push_back(x);
        }
        else
            GetMany()->push_back(x);
    }
    u32 Find(T x) const
    {
        if (IsOne())
            return *GetOne() == x ? 0 : -1;
        if (IsMany())
            return GetMany()->FindIndex(x);
        return c_notFound;
    }
    // The last one takes its place
    void RemoveFast(u32 i)
    {
        if (IsOne())
        {
            if (i == 0)
            {
                T* one = GetOne();
                m_data = 0;
                delete one;
                return;
            }
        }
        if (IsMany())
            GetMany()->RemoveFast(i);
    }
    void clear()
    {
        if (IsOne())
        {
            T* one = GetOne();
            m_data = 0;
            delete one;
        }
        else if (IsMany())
            GetMany()->clear();
    }

private:
    bbool IsEmpty() const { return m_data == 0; }
    bbool IsOne() const { return (m_data & 1) == 0; }
    bbool IsMany() const { return (m_data & 1) == 1; }
    // NULL if there are more
    T* GetOne() const
    {
        if (IsOne())
        {
            union {
                u32 address;
                T* one;
            } x;
            x.address = m_data & ~1;
            return x.one;
        }
        return NULL;
    }
    // NULL if there aren't
    Vector<T>* GetMany() const
    {
        if (IsMany())
        {
            union {
                u32 address;
                Vector<T>* many;
            } x;
            x.address = m_data & ~1;
            return x.many;
        }
        return NULL;
    }
    void SetOne(T* x) { m_data = reinterpret_cast<u32>(x); }
    void SetMany(Vector<T>* x) { m_data = reinterpret_cast<u32>(x) | 1; }
    void SetFirst(const T& x) { SetOne(new (Allocate(sizeof(T), MemoryId_World)) T(x)); }
    void SetEmpty() { m_data = 0; }
    void SetVector() { SetMany(new (Allocate(sizeof(Vector<T>), MemoryId_World)) Vector<T>(Allocator<T>().SetMemoryId(MemoryId_World))); }
    void MakeMany()
    {
        T* one = GetOne();
        SetEmpty();
        SetVector();
        if (one)
        {
            GetMany()->push_back(*one);
            delete one;
        }
    }

    // The lowest bit says that it points to a vector
    u32 m_data;
};

}  // namespace engine

#endif  // ENGINE_ONE_OR_MANY_H
