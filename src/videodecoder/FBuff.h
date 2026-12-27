#ifndef VIDEODECODER_FBUFF_H
#define VIDEODECODER_FBUFF_H

#include <algorithm>
#include <stddef.h>

namespace videodecoder {

// Who the memory of a buffer belongs to
class FBuffOwner {
public:
    virtual void Unk08() = 0;
    virtual void AddRef() = 0;
    virtual void Release() = 0;
};

// A piece of memory that is freed when nothing uses it any more
class FBuff {
public:
    static FBuff* Create(void* data, long long size, FBuffOwner* owner);

    FBuff(void* data, long long size, FBuffOwner* owner);
    ~FBuff();

    void AddRef() { ++m_refs; }
    void Release()
    {
        if (--m_refs == 0)
            Destroy();
    }
    void Set(void* data, long long size);
    void* GetData() const { return m_data; }
    long long GetSize() const { return m_size; }

private:
    void Destroy();

    int m_refs;
    void* m_data;
    long long m_size;
    FBuffOwner* m_owner;
};

// Keeps a buffer alive
class FBuffPtr {
public:
    FBuffPtr() : m_buffer(NULL) {}
    FBuffPtr(FBuff* buffer) : m_buffer(buffer)
    {
        if (m_buffer)
            m_buffer->AddRef();
    }
    FBuffPtr(const FBuffPtr& x) : m_buffer(x.m_buffer)
    {
        if (m_buffer)
            m_buffer->AddRef();
    }
    ~FBuffPtr()
    {
        if (m_buffer)
            m_buffer->Release();
        m_buffer = NULL;
    }

    FBuffPtr& operator=(const FBuffPtr& x)
    {
        FBuffPtr(x).Swap(*this);
        return *this;
    }
    void Reset() { FBuffPtr().Swap(*this); }
    void Swap(FBuffPtr& x) { std::swap(m_buffer, x.m_buffer); }

    FBuff* Get() const { return m_buffer; }
    FBuff* operator->() const { return m_buffer; }
    operator bool() const { return m_buffer != NULL; }
    bool operator!() const { return m_buffer == NULL; }

    friend bool operator==(const FBuffPtr& a, const FBuffPtr& b) { return a.m_buffer == b.m_buffer; }

private:
    FBuff* m_buffer;
};

}  // namespace videodecoder

#endif
