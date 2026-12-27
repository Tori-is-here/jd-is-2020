#ifndef VIDEODECODER_FBUFF_H
#define VIDEODECODER_FBUFF_H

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

private:
    void Destroy();

    int m_refs;
    void* m_data;
    long long m_size;
    FBuffOwner* m_owner;
};

}  // namespace videodecoder

#endif
