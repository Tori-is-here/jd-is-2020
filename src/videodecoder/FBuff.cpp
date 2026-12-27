#include "FBuff.h"
#include "Memory.h"

namespace videodecoder {




FBuff* FBuff::Create(void* data, long long size, FBuffOwner* owner)
{
    return new (Alloc(sizeof(FBuff), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Buffer)) FBuff(data, size, owner);
}

FBuff::FBuff(void* data, long long size, FBuffOwner* owner) : m_refs(0), m_data(data), m_size(size), m_owner(owner)
{
    if (m_owner)
        m_owner->AddRef();
}

FBuff::~FBuff()
{
    if (m_owner)
        m_owner->Release();
    m_data = NULL;
    m_size = 0;
}






void FBuff::Destroy()
{
    Delete(this, __FILE__, __LINE__);
}

void FBuff::Set(void* data, long long size)
{
    m_data = data;
    m_size = size;
}

}  // namespace videodecoder
