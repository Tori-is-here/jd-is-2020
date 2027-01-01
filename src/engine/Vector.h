#ifndef ENGINE_VECTOR_H
#define ENGINE_VECTOR_H

#include "EngineTypes.h"

namespace engine {

template <class T>
inline T* Construct(T* p, const T& x)
{
    new (p) T(x);
    return p;
}

// The same, for an element that is moved to new memory
template <class T>
inline T* ConstructMoved(T* p, const T& x)
{
    const T& from = x;
    new (p) T(from);
    return p;
}

template <class T>
inline void Destroy(T* p) { p->~T(); }

template <class T>
inline bbool IsEqual(const T& a, const T& b) { return a == b; }
template <class I>
inline bbool IsDifferent(const I& a, const I& b) { return a != b; }

// Where x is, or last
template <class I, class T>
inline I Find(I first, I last, const T& x)
{
    for (; IsDifferent(first, last); ++first)
    {
        if (IsEqual(*first, x))
            return first;
    }
    return last;
}

// Where the function is true, or last
template <class I, class F>
inline I FindIf(I first, I last, const F& function)
{
    for (; IsDifferent(first, last); ++first)
    {
        if (function(*first))
            return first;
    }
    return last;
}

template <class T>
class Allocator {
public:
    // It has no constructors, so copying it copies the byte that an empty class still has
    Allocator& operator=(const Allocator& x) { return *this; }
    Allocator& GetSelf() { return GetBase(); }
    Allocator& GetBase() { return *this; }
    const Allocator& GetSelf() const { return *this; }
    // The same, for the constructor of VectorPointer
    Allocator& Assign(const Allocator& x) ALWAYS_INLINE { return *this; }

    T* Allocate(u32 count, const void*, bbool unk) { return static_cast<T*>(engine::Allocate(count * sizeof(T), unk)); }
    void Deallocate(T*& data) { Free(data); }
    u32 GetMemoryId(u32) const { return MemoryId_Std; }
    // Does nothing
    const Allocator& SetMemoryId(u32) const { return *this; }
};

template <class T>
struct VectorPointer {
    VectorPointer() : m_data(NULL) {}
    VectorPointer(const Allocator<T>& a, T* const& data) : m_data(data) { GetSelf().Assign(a); }

    T*& Get() { return m_data; }
    // The same, but the game calls it in another way
    T*& GetElements() { return Get(); }
    T* const& Get() const { return m_data; }
    // It has no members
    Allocator<T>& GetAllocator() { return *reinterpret_cast<Allocator<T>*>(this); }
    const Allocator<T>& GetAllocator() const { return *reinterpret_cast<const Allocator<T>*>(this); }
    Allocator<T>& GetSelf() ALWAYS_INLINE { return *reinterpret_cast<Allocator<T>*>(this); }
    Allocator<T>& GetAllocatorData() ALWAYS_INLINE { return GetAllocator(); }
    const Allocator<T>& GetAllocatorData() const ALWAYS_INLINE { return GetAllocator(); }
    T*& GetData() ALWAYS_INLINE { return Get(); }
    T* const& GetData() const ALWAYS_INLINE { return Get(); }

    T* m_data;
};

template <class T>
struct VectorData : VectorPointer<T> {
    VectorData() {}
    VectorData(const Allocator<T>&) : VectorPointer<T>(Allocator<T>(), NULL) {}
};

template <class T>
struct IteratorBase {
    IteratorBase() {}
    IteratorBase(T* p) : m_p(p) {}

    bool operator>=(const IteratorBase& x) const { return m_p >= x.m_p; }

    T* m_p;
};

template <class T>
class VectorBase : public Allocator<T> {
public:
    class Iterator : public IteratorBase<T> {
    public:
        typedef T Value;

        Iterator() {}
        Iterator(T* p) : IteratorBase<T>(p) {}

        T& operator*() const { return *this->m_p; }
        T* operator->() const { return this->m_p; }
        bool operator==(const Iterator& x) const { return this->m_p == x.m_p; }
        bool operator!=(const Iterator& x) const { return this->m_p != x.m_p; }
        bool operator<(const Iterator& x) const { return this->m_p < x.m_p; }
        s32 operator-(const Iterator& x) const { return this->m_p - x.m_p; }
        Iterator& operator+=(s32 x)
        {
            this->m_p += x;
            return *this;
        }
        Iterator& operator-=(s32 x)
        {
            this->m_p -= x;
            return *this;
        }
        Iterator operator+(s32 x) const
        {
            Iterator result = *this;
            return result += x;
        }
        Iterator operator-(s32 x) const
        {
            Iterator result = *this;
            return result -= x;
        }
        Iterator& operator--()
        {
            --this->m_p;
            return *this;
        }
        Iterator& operator++()
        {
            ++this->m_p;
            return *this;
        }
    };

    VectorBase(const Allocator<T>& a) : m_data(a) { Init(); }
    // With a number of elements
    static void ConstructAll(T* p, u32 count)
    {
        for (u32 i = 0; i < count; ++p, ++i)
            Construct(p, T());
    }
    VectorBase(u32 count, const Allocator<T>& a) : m_data(a)
    {
        if (count)
        {
            m_data.Get() = this->Allocate(count, this, 1);
            ConstructAll(m_data.Get(), count);
        }
        else
            m_data.Get() = NULL;
        m_capacity = count;
        m_size = count;
        m_static = 0;
    }
    VectorBase(const VectorBase& x) : Allocator<T>(x)
    {
        m_data.GetAllocator() = x.m_data.GetAllocator();
        Init();
        *this = x;
    }
    ~VectorBase()
    {
        if (!m_static)
        {
            clear();
            this->Deallocate(m_data.Get());
            Init();
        }
    }

    VectorBase& operator=(const VectorBase& x)
    {
        if (&x == this)
            return *this;
        m_data.GetAllocatorData() = x.m_data.GetAllocatorData();
        if (x.m_size > m_capacity)
        {
            T* data = this->Allocate(x.m_capacity, this, m_data.GetAllocator().GetMemoryId(115));
            T* to = data;
            for (u32 i = 0; i < x.m_size; ++i)
                Construct(to++, x.m_data.GetData()[i]);
            clear();
            this->Deallocate(m_data.GetData());
            m_capacity = x.m_capacity;
            m_data.GetData() = data;
        }
        else
        {
            for (u32 i = 0; i < m_size; ++i)
                Destroy(&m_data.GetData()[i]);
            T* to = m_data.GetData();
            for (u32 i = 0; i < x.m_size; ++i)
                Construct(to++, x.m_data.GetData()[i]);
        }
        m_size = x.m_size;
        return *this;
    }

    u32 size() const { return m_size; }
    u32 capacity() const { return m_capacity; }
    T& operator[](u32 i) { return m_data.m_data[i]; }
    const T& operator[](u32 i) const { return GetAt(i); }
    const T& GetAt(u32 i) const { return m_data.Get()[i]; }
    const T* begin() const { return m_data.m_data; }
    const T* end() const { return m_data.m_data + size(); }
    Iterator begin() { return Iterator(m_data.GetData()); }
    Iterator end() { return Iterator(m_data.GetData() + size()); }

    Iterator First() const { return const_cast<VectorBase*>(this)->begin(); }
    Iterator Last() const { return const_cast<VectorBase*>(this)->end(); }
    void clear()
    {
        if (m_data.Get())
        {
            for (u32 i = 0; i < size(); ++i)
                Destroy(&m_data.Get()[i]);
        }
        m_size = 0;
    }

    // The same for elements that need no destructor
    void RemoveAll() { m_size = 0; }

    // Uses memory that isn't the vector's own
    void SetStatic(void* data, u32 count)
    {
        if (!m_static)
        {
            clear();
            this->Deallocate(m_data.Get());
        }
        m_data.Get() = static_cast<T*>(data);
        for (u32 i = 0; i < count; ++i)
            Construct(&m_data.Get()[i], T());
        m_size = count;
        m_capacity = count;
        m_static = 1;
    }

    void push_back(const T& x)
    {
        if (size() >= capacity())
            reserve(size() + 1, 0);
        Construct(m_data.GetElements() + m_size, x);
        ++m_size;
    }

    // The new element is not set
    T& push_back()
    {
        if (size() >= capacity())
            reserve(size() + 1, 0);
        ++m_size;
        return back();
    }

    // The new element is made in its place
    T& push_new()
    {
        if (size() >= capacity())
            reserve(size() + 1, 0);
        new (m_data.Get() + size()) T;
        ++m_size;
        return back();
    }

    void Reserve(u32 count) { reserve(count, 0); }
    T& back() { return m_data.Get()[m_size - 1]; }
    void RemoveLast()
    {
        u32 last = m_size - 1;
        if (m_size)
            m_size = last;
    }

    void swap(VectorBase& x);
    // Also frees the memory
    void Release()
    {
        VectorBase empty((Allocator<T>()));
        empty.swap(*this);
    }

    void pop_back()
    {
        u32 count = m_size;
        if (count)
            m_size = count - 1;
    }

    void erase(Iterator i)
    {
        EraseAt(size() - 1, (reinterpret_cast<u32>(i.m_p) - reinterpret_cast<u32>(m_data.Get())) / sizeof(T));
        --m_size;
    }

    // The same, but compiled in another way
    Iterator Erase(Iterator i) NEVER_INLINE
    {
        EraseOne(i);
        --m_size;
        return i;
    }
    void EraseIndex(u32 i) { Erase(begin() + i); }
    Iterator Erase(Iterator i, u32 count) NEVER_INLINE
    {
        u32 index = (reinterpret_cast<u32>(i.m_p) - reinterpret_cast<u32>(m_data.Get())) / sizeof(T);
        RemoveAt(size() - count, index);
        m_size -= count;
        return i;
    }

    void RemoveAt(u32 i) { erase(Iterator(m_data.Get() + i)); }
    // The same, but compiled in another way
    void RemoveIndex(u32 i)
    {
        EraseAt(size() - 1, (reinterpret_cast<u32>(m_data.m_data + i) - reinterpret_cast<u32>(m_data.m_data)) / sizeof(T));
        --m_size;
    }
    // Where x is, or -1
    s32 FindIndex(T x) const
    {
        for (u32 i = 0; i < size(); ++i)
        {
            if (m_data.Get()[i] == x)
                return i;
        }
        return -1;
    }
    // The last one takes its place
    void RemoveFast(u32 i)
    {
        *Iterator(m_data.Get() + i) = back();
        pop_back();
    }
    // The same, but compiled in another way
    void EraseFast(u32 i)
    {
        m_data.Get()[i] = back();
        if (m_size)
            --m_size;
    }
    // The same for larger elements, with calls
    void ReplaceByLast(u32 i)
    {
        GetElement(i) = GetLast();
        RemoveBack();
    }
    T& GetElement(u32 i) NEVER_INLINE { return m_data.Get()[i]; }
    T& GetLast() NEVER_INLINE { return m_data.Get()[size() - 1]; }
    // Returns whether there was an element
    bbool RemoveBack() NEVER_INLINE
    {
        if (size())
        {
            Destroy(&m_data.Get()[size() - 1]);
            --m_size;
            return 1;
        }
        return 0;
    }
    // The same, but compiled in another way
    void SwapRemove(s32 i)
    {
        m_data.Get()[i] = (*this)[m_size - 1];
        pop_back();
    }
    void Remove(const T& x)
    {
        s32 i = FindIndex(x);
        if (i >= 0)
            RemoveAt(i);
    }
    // x is put before the element
    void insert(Iterator i, const T& x)
    {
        u32 index = (reinterpret_cast<u32>(i.m_p) - reinterpret_cast<u32>(m_data.Get())) / sizeof(T);
        Grow(size() + 1, index, 0);
        Construct(m_data.Get() + index, x);
        ++m_size;
    }

    Iterator Insert(Iterator i, const T& x) NEVER_INLINE { return InsertCount(i, 1, x); }
    void InsertIndex(u32 i, const T& x) { Insert(begin() + i, x); }
    Iterator insert(Iterator i, u32 count, const T& x) { return InsertCount(i, count, x); }

    // Puts all from first to last before the element. Returns the last one of them
    template <class I>
    Iterator insert(Iterator at, I first, I last)
    {
        if (last.m_p < first.m_p)
            return end();
        u32 count = (reinterpret_cast<u32>(last.m_p) - reinterpret_cast<u32>(first.m_p)) / sizeof(T);
        u32 index = (reinterpret_cast<u32>(at.m_p) - reinterpret_cast<u32>(m_data.Get())) / sizeof(T);
        Grow(size() + count, index, 0);
        T* to = m_data.Get() + index;
        for (u32 i = 0; i < count; ++first, ++i)
            Construct(to++, *first);
        m_size += count;
        return Iterator(to - 1);
    }

    // The same as resize, but isn't faster for 0
    void SetSize(u32 count)
    {
        if (count != size())
        {
            if (size() < count)
            {
                reserve(count, 1);
                for (u32 i = size(); i < count; ++i)
                    Construct(&m_data.Get()[i], T());
            }
            else
                Shrink(count);
            m_size = count;
        }
    }

    // New elements are copies of x
    void resize(u32 count, const T& x)
    {
        if (count != size())
        {
            if (size() < count)
            {
                reserve(count, 1);
                for (u32 i = m_size; i < count; ++i)
                {
                    T* p = &m_data.Get()[i];
                    Construct(p, x);
                }
            }
            else
                Shrink(count);
            m_size = count;
        }
    }

    void resize(u32 count)
    {
        if (count == 0)
            clear();
        else
        {
            if (count == size())
                return;
            if (size() < count)
            {
                reserve(count, 1);
                Fill(m_data.Get(), m_size, count);
            }
            else if (count)
                Shrink(count);
        }
        m_size = count;
    }

protected:
    void Init()
    {
        m_capacity = 0;
        m_data.m_data = NULL;
        m_size = 0;
        m_static = 0;
    }

    // Constructs the elements from first to last
    static void Fill(T* data, u32 first, u32 last)
    {
        for (u32 i = first; i < last; ++i)
            Construct(&data[i], T());
    }

    void Shrink(u32 count) { RemoveAt(count, count); }

    // Leaves count elements, by removing some from at
    void RemoveAt(const u32 count, const u32 at)
    {
        u32 removed = size() - count;
        if (size() > count)
        {
            T* p = m_data.Get() + at;
            for (u32 i = 0; i < removed; ++i, ++p)
                Destroy(p);
            u32 after = size() - (at + removed);
            if (after)
            {
                T* to = m_data.Get() + at;
                T* from = m_data.Get() + (at + removed);
                for (u32 i = 0; i < after; ++i, ++from, ++to)
                {
                    Construct(to, *from);
                    Destroy(from);
                }
            }
        }
    }

    // Puts x before the element, count times. Returns the first one of them
    Iterator InsertCount(Iterator i, u32 count, const T& x)
    {
        u32 index = (reinterpret_cast<u32>(i.m_p) - reinterpret_cast<u32>(m_data.Get())) / sizeof(T);
        Grow(size() + count, index, 0);
        T* p = m_data.Get() + index;
        for (u32 n = 0; n < count; ++n)
            Construct(p + n, x);
        m_size += count;
        return Iterator(p);
    }

    void EraseOne(Iterator i)
    {
        u32 index = (reinterpret_cast<u32>(i.m_p) - reinterpret_cast<u32>(m_data.Get())) / sizeof(T);
        EraseAt(size() - 1, index);
    }

    // The same, for erase
    void EraseAt(u32 count, u32 at)
    {
        u32 removed = size() - count;
        if (size() > count)
        {
            T* p = m_data.Get() + at;
            for (u32 i = 0; i < removed; ++i, ++p)
                Destroy(p);
            u32 after = size() - (at + removed);
            if (after)
            {
                T* to = m_data.Get() + at;
                T* from = m_data.Get() + (at + removed);
                for (u32 i = 0; i < after; ++i, ++from, ++to)
                {
                    Construct(to, *from);
                    Destroy(from);
                }
            }
        }
    }

    void reserve(u32 count, bbool exact) { Grow(count, size(), exact); }
    void Grow(u32 count, u32 at, bbool exact);
    u32 GetGrowth(u32 count)
    {
        u32 capacity = m_capacity + (m_capacity >> 1);
        return count > capacity ? count : capacity;
    }

    u32 m_capacity;
    u32 m_static : 1;  // the elements aren't the vector's own
    u32 m_size : 31;
    VectorData<T> m_data;
};


template <class T>
void VectorBase<T>::swap(VectorBase& x)
{
    T* data = m_data.m_data;
    m_data.m_data = x.m_data.m_data;
    x.m_data.m_data = data;
    u32 capacity = m_capacity;
    m_capacity = x.m_capacity;
    x.m_capacity = capacity;
    u32 size = m_size;
    m_size = x.m_size;
    x.m_size = size;
}

// Makes room for count elements, with a gap before the elements from at
template <class T>
void VectorBase<T>::Grow(u32 count, u32 at, bbool exact)
{
    u32 capacity = count;
    if (m_capacity >= count)
    {
        if (at == size())
            return;
    }
    {
        T* const old = m_data.m_data;
        T* data = m_data.m_data;
        if (m_capacity < count)
        {
            if (!exact)
                capacity = GetGrowth(count);
            data = this->Allocate(capacity, this, 1);
            m_capacity = capacity;
        }
        if (data)
        {
            if (old)
            {
                if (data != old)
                {
                    T* to = data;
                    for (u32 i = 0; i < at; ++i, ++to)
                    {
                        ConstructMoved(to, old[i]);
                        Destroy(&old[i]);
                    }
                }
                if (at != size())
                {
                    T* to = data + count - 1;
                    for (s32 i = size() - 1; i >= (s32)at; --i, --to)
                    {
                        ConstructMoved(to, old[i]);
                        Destroy(&old[i]);
                    }
                }
                if (data != old)
                    Free(old);
            }
        }
        m_data.m_data = data;
    }
}

template <class T>
class Vector : public VectorBase<T> {
public:
    Vector() : VectorBase<T>(Allocator<T>()) {}
    explicit Vector(const Allocator<T>& a) : VectorBase<T>(a) {}
    explicit Vector(u32 count) : VectorBase<T>(count, Allocator<T>()) {}
    Vector(u32 count, const Allocator<T>& a) : VectorBase<T>(count, a) {}
    ~Vector() { this->clear(); }
};

}  // namespace engine

#endif  // ENGINE_VECTOR_H
