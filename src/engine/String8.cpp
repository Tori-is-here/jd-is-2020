#include "String8.h"

#include "Archive.h"
#include "SmallVector.h"
#include "Thread.h"
#include "Vector.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cctype>

extern "C" int stricmp(const char* a, const char* b);

namespace engine {

const String8 String8::c_empty;

void String8::Serialize(Archive& archive)
{
    if (!archive.IsReading())
    {
        u32 length = m_length;
        archive.Serialize(length);
        archive.SerializeBytes(const_cast<char*>(CStr()), length);
        if (m_data)
            m_data[length] = '\0';
    }
    else
    {
        u32 length;
        archive.Serialize(length);
        Reserve(length, 1);
        archive.SerializeBytes(m_data, length);
        if (m_data)
            m_data[length] = '\0';
        m_length = length;
    }
}

// Unlike Min, this doesn't copy the value
template <class T>
inline const T& GetSmaller(const T& a, const T& b) ALWAYS_INLINE;
template <class T>
inline const T& GetSmaller(const T& a, const T& b) { return b < a ? b : a; }

inline bbool IsOutside(int c) { return c < 0 || c >= 256; }
inline int IsSpace(int c)
{
    return IsOutside(c) ? 0 : _current_locale.ctype_cmpt_ptr->ctype_map_ptr[c] & ctype_space;
}

static const char s_empty[] = "";

// The memory of a short string
struct ShortText {
    static const u32 c_size = 0x80;

    ShortText() { FillMemory(m_text, 0, sizeof(m_text)); }

    char m_text[c_size];
};

// The short strings of a thread
class StringPool {
public:
    StringPool()
    {
        m_thread = ThreadInfo::c_count;
        m_count = 0;
        m_texts = NULL;
        m_free.Clear();
        m_mutex.Clear();
    }

    // Gives back a text of this thread's pool in another thread
    void Release(u32 index);
    void Update();

    u32 m_thread;
    u32 m_count;
    ShortText* m_texts;
    SmallVector<u32, 1, 5> m_released;  // given back by other threads
    SmallVector<u32, 1, 5> m_free;
    Mutex m_mutex;
};

struct StringPools {
    ShortText* m_texts;
    StringPool m_pools[ThreadInfo::c_count];
};

static StringPools* s_pools;

void String8::DestroyPools()
{
    if (s_pools)
    {
        for (u32 i = 0; i < ThreadInfo::c_count; ++i)
            s_pools->m_pools[i].m_mutex.Shutdown();
        if (s_pools->m_texts)
        {
            delete[] s_pools->m_texts;
            s_pools->m_texts = NULL;
        }
        delete s_pools;
        s_pools = NULL;
    }
}

void String8::UpdatePool()
{
    if (s_pools)
    {
        u32 thread = GetThread();
        if (thread != c_noThread)
            s_pools->m_pools[thread].Update();
    }
}

void String8::CreatePools()
{
    s_pools = new ((MemoryId)2) StringPools;

    u32 count = 0;
    for (u32 i = 0; i < ThreadInfo::c_count; ++i)
        count += g_threadInfo[i].m_stringCount;
    s_pools->m_texts = new ((MemoryId)2) ShortText[count];

    count = 0;
    for (u32 i = 0; i < ThreadInfo::c_count; ++i)
    {
        StringPool& pool = s_pools->m_pools[i];
        pool.m_thread = i;
        pool.m_mutex.Init();
        u32 poolCount = g_threadInfo[i].m_stringCount;
        pool.m_count = poolCount;
        pool.m_texts = &s_pools->m_texts[count];
        pool.m_free.Reserve(poolCount);
        for (u32 j = 0; j < poolCount; ++j)
            pool.m_free.Add(j);
        count += poolCount;
    }
}

String8& String8::TrimLeft()
{
    if (m_data == NULL)
        return *this;

    char* p = m_data;
    char* to = p;
    char* end = p + m_length;
    while (p < end && IsSpace(*p))
    {
        m_length--;
        ++p;
    }
    if (p != to)
    {
        while (p <= end)
            *to++ = *p++;
    }
    return *this;
}

String8& String8::TrimRight()
{
    if (m_length == 0)
        return *this;

    char* p = m_data + m_length - 1;
    while (p >= m_data && IsSpace(*p))
        --p;
    Truncate(p + 1 - m_data);
    return *this;
}

void String8::Truncate(u32 length)
{
    if (length < m_length)
    {
        m_data[length] = '\0';
        m_length = length;
    }
}

void String8::Set(const String8& x, u32 begin, u32 end)
{
    if (begin < x.m_length && begin < end)
    {
        if (end > x.m_length)
            end = x.m_length;
        u32 length = end - begin;
        Reserve(length, 1);
        const char* text = x.CStr() + begin;
        CopyMemory(m_data, text, length);
        m_data[length] = '\0';
        m_length = length;
    }
    else
        Clear();
}

bbool String8::IsAscii(const char* text)
{
    if (text == NULL)
        return 0;
    while (*text)
    {
        if (static_cast<u8>(*text) >= 0x80)
            return 0;
        ++text;
    }
    return 1;
}

void String8::SetFormat(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    SetFormatV(format, args);
    va_end(args);
}

void String8::SetFormatV(const char* format, va_list args)
{
    char text[0x180];
    vsnprintf(text, sizeof(text), format, args);
    Set(text);
    UpdateLength();
}

void String8::Set(const String8& x)
{
    if (this == &x)
        return;

    u32 length = x.GetLength();
    if (length == 0)
        Clear();
    else
    {
        if (m_capacity < length)
            Reserve(length, 1);
        CopyMemory(m_data, x.CStr(), length);
        m_data[length] = '\0';
        m_length = length;
        m_length = length;
    }
}

inline u32 GetTextLength(const char* text) { return text == NULL ? 0 : strlen(text); }

void String8::Set(const char* text)
{
    if (text == m_data)
        return;

    char* data = m_data;
    u32 length = GetTextLength(text);
    if (length == 0)
    {
        if (data)
            *data = '\0';
        m_length = 0;
    }
    else
    {
        Reserve(length, 1);
        CopyMemory(m_data, text, length);
        m_data[length] = '\0';
        m_length = length;
    }
}

void String8::Set(const char* text, u32 length)
{
    if (length == 0 || text == NULL)
    {
        Clear();
        return;
    }

    u32 textLength = GetLength(text, length);
    Reserve(length, 1);
    if (textLength < length)
        length = textLength;
    CopyMemory(m_data, text, length);
    m_data[length] = '\0';
    m_length = length;
}

bbool String8::AllocateFromPool()
{
    // Only for strings on the stack
    char stack;
    if ((abs)(reinterpret_cast<s32>(this) - reinterpret_cast<s32>(&stack)) >= 0x1000 || s_pools == NULL)
        return 0;

    u32 thread = GetThread();
    if (thread == c_noThread)
        return 0;

    StringPool& pool = s_pools->m_pools[thread];
    u32 index = pool.m_free.GetSize() == 0 ? 0xFFFFFFFF : pool.m_free.RemoveLast();
    if (index >= pool.m_count)
        return 0;

    m_data = pool.m_texts[index].m_text;
    m_capacity = ShortText::c_size - 1;
    Clear();
    m_poolIndex = index;
    m_thread = thread;
    return 1;
}

// Takes memory of its own for a string of a length
inline void String8::AllocateText(u32 length)
{
    m_poolIndex = c_noPool;
    m_capacity = length;
    m_data = new char[length + 1];
    Clear();
}

// Gives the string's text back to the pool that it is from
inline void String8::ReturnText(u32 index, bbool clear)
{
    StringPool& pool = s_pools->m_pools[m_thread];
    if (clear)
        pool.m_texts[index].m_text[0] = '\0';
    if (m_thread == GetThread())
        pool.m_free.Add(index);
    else
        pool.Release(index);
}

void String8::Reserve(u32 length, bbool clear)
{
    const u32 index = GetPoolIndex();
    if (index != c_noPool)
    {
        if (length < ShortText::c_size)
        {
            if (clear)
                Clear();
            return;
        }

        AllocateText(length);

        ReturnText(index, clear);
    }
    else
    {
        if (m_data == NULL && length < ShortText::c_size && AllocateFromPool())
        {
            if (clear)
                Clear();
            return;
        }
        if (m_capacity < length)
        {
            if (m_data && clear)
            {
                delete[] m_data;
                m_data = NULL;
            }
            AllocateText(length);
        }
    }
    if (clear)
        Clear();
}

void String8::Release(char* data)
{
    if (data == NULL)
        return;
    if (m_poolIndex != c_noPool)
    {
        if (s_pools == NULL)
            return;
        StringPool& pool = s_pools->m_pools[m_thread];
        m_capacity = 0;
        m_data = NULL;
        Clear();
        if (m_thread == GetThread())
            pool.m_free.Add(m_poolIndex);
        else
            pool.Release(m_poolIndex);
    }
    else
        delete[] data;
}

String8& String8::ToLower()
{
    char* p = m_data;
    if (p == NULL)
        return *this;
    for (; *p; ++p)
    {
        if (*p >= 'A' && *p <= 'Z')
            *p += 'a' - 'A';
    }
    return *this;
}

String8& String8::ToUpper()
{
    char* p = m_data;
    if (p == NULL)
        return *this;
    for (; *p; ++p)
    {
        if (*p >= 'a' && *p <= 'z')
            *p -= 'a' - 'A';
    }
    return *this;
}

bbool String8::Equals(const String8& x, bbool ignoreCase) const
{
    if (m_data == NULL || x.CStr() == NULL)
        return 0;
    if (m_length != x.m_length)
        return 0;
    if (ignoreCase)
        return stricmp(CStr(), x.CStr()) == 0;
    if (IsEmpty())
        return x.IsEmpty();
    if (m_length != x.m_length)
        return 0;
    return memcmp(m_data, x.CStr(), m_length) == 0;
}

bbool String8::Equals(const char* text) const
{
    if (text == NULL)
        return 0;
    if (m_data == NULL && *text == '\0')
        return 1;
    if (m_data == NULL)
        return 0;
    if (m_length == 0)
        return *text == '\0';
    return strcmp(m_data, text) == 0;
}

String8 operator+(const String8& a, const String8& b)
{
    String8 result("");
    result += a;
    result += b;
    return result;
}

void String8::operator+=(char c)
{
    if (m_data == NULL)
    {
        char text[2] = {0};
        text[0] = c;
        Set(text);
    }
    else
    {
        String8 copy;
        char* old = m_data;
        bbool wasInPool = m_poolIndex != c_noPool;
        u32 length = m_length;
        u32 newLength = length + 1;
        Reserve(newLength, 0);
        if (old != m_data)
        {
            CopyMemory(m_data, old, length);
            m_data[length] = '\0';
            m_length = length;
        }
        m_data[length] = c;
        m_data[newLength] = '\0';
        m_length = newLength;
        if (old != m_data && !wasInPool)
            Release(old);
    }
}

void String8::operator+=(const String8& x)
{
    char* old = m_data;
    if (old == NULL)
        Set(x);
    else
    {
        bbool wasInPool = m_poolIndex != c_noPool;
        u32 length = m_length;
        u32 added = x.m_length;
        u32 newLength = length + added;
        Reserve(newLength, 0);
        if (old != m_data)
        {
            CopyMemory(m_data, old, length);
            m_data[length] = '\0';
            m_length = length;
        }
        CopyMemory(m_data + length, x.CStr(), added);
        m_data[newLength] = '\0';
        m_length = newLength;
        if (old != m_data && !wasInPool)
            Release(old);
    }
}

void String8::operator+=(const char* text)
{
    char* old = m_data;
    if (old == NULL)
        Set(text);
    else
    {
        bbool wasInPool = m_poolIndex != c_noPool;
        u32 length = m_length;
        u32 added = strlen(text);
        u32 newLength = length + added;
        Reserve(newLength, 0);
        if (old != m_data)
        {
            CopyMemory(m_data, old, length);
            m_data[length] = '\0';
            m_length = length;
        }
        CopyMemory(m_data + length, text, added);
        m_data[newLength] = '\0';
        m_length = newLength;
        if (old != m_data && !wasInPool)
            Release(old);
    }
}

const char* String8::CStr() const
{
    return m_data == NULL ? s_empty : m_data;
}

bbool String8::ToBool() const
{
    String8 text(*this);
    text.ToLower();
    if (text.Equals("true") || text.Equals("yes") || text.Equals("1"))
        return 1;
    return 0;
}

s32 String8::ToS32() const
{
    return ToS64();
}

u32 String8::ToU32() const
{
    return ToU64();
}

s64 String8::ToS64() const
{
    if (IsEmpty())
        return 0;

    const char* p = m_data;
    u32 length = m_length;
    s64 value = 0;
    u32 i = 0;
    bbool isNegative = 0;
    if (*p == '-')
    {
        isNegative = 1;
        i = 1;
    }
    for (; i < length; ++i)
    {
        if (p[i] < '0' || p[i] > '9')
            break;
        value = value * 10 + ((s64)p[i] - '0');
    }
    return isNegative ? -value : value;
}

u64 String8::ToU64() const
{
    if (IsEmpty())
        return 0;

    const char* p = m_data;
    u64 value = 0;
    for (u32 i = 0; i < m_length; ++i)
    {
        if (p[i] < '0' || p[i] > '9')
            break;
        value = value * 10 + ((u64)p[i] - '0');
    }
    return value;
}

bbool String8::IsHex() const
{
    for (u32 i = 0; i < m_length; ++i)
    {
        char c = m_data[i];
        bbool isDigit = 0;
        if (c >= '0' && c <= '9')
            isDigit = 1;
        else if (c >= 'a' && c <= 'f')
            isDigit = 1;
        else if (c >= 'A' && c <= 'F')
            isDigit = 1;
        if (!isDigit)
            return 0;
    }
    return 1;
}

f32 String8::ToF32() const
{
    return atof(CStr());
}

f64 String8::ToF64() const
{
    return atof(CStr());
}

void String8::SetS32(s32 x)
{
    SetFormat("%d", x);
}

void String8::SetU32(u32 x)
{
    SetFormat("%u", x);
}

void String8::SetS64(s64 x)
{
    SetFormat("%lld", x);
}

void String8::SetU64(u64 x)
{
    SetFormat("%llu", x);
}

void String8::SetF32(f32 x)
{
    SetFormat("%f", x);
}

u32 String8::CopyTo(char* to, u32 size) const
{
    if (size == 0)
        return 0;

    u32 length = GetSmaller<u32>(size - 1, m_length);
    CopyMemory(to, m_data, length);
    to[length] = '\0';
    return length;
}

const char* String8::Find(char c, bbool fromEnd, s32* index) const
{
    if (index)
        *index = -1;
    if (m_data == NULL)
        return NULL;

    if (fromEnd)
    {
        s32 i = m_length - 1;
        const char* p = m_data + m_length - 1;
        while (p >= m_data && *p != c)
        {
            --i;
            --p;
        }
        if (*p == c)
        {
            if (index)
                *index = i;
            return p;
        }
    }
    else
    {
        s32 i = 0;
        const char* p = m_data;
        while (*p && *p != c)
        {
            ++i;
            ++p;
        }
        if (*p == c)
        {
            if (index)
                *index = i;
            return p;
        }
    }
    return NULL;
}

const char* String8::Find(const char* text, bbool fromEnd, s32* index, u32 start) const
{
    if (index)
        *index = -1;
    if (text == NULL)
        return NULL;
    if (m_data == NULL)
        return NULL;

    const char* last;
    s32 i;
    s32 length;
    const char* p;
    bbool found;
    length = GetTextLength(text);
    const s32 size = m_length;
    if (size < length)
        return NULL;

    found = 0;
    if (fromEnd)
    {
        p = m_data + size;
        p -= length;
        i = size - length;
        while (p >= m_data)
        {
            if (memcmp(text, p, length) == 0)
            {
                found = 1;
                break;
            }
            --p;
            --i;
        }
    }
    else
    {
        p = m_data + start;
        i = 0;
        last = p + length;
        while (*p && last <= m_data + size)
        {
            if (memcmp(text, p, length) == 0)
            {
                found = 1;
                break;
            }
            ++i;
            ++last;
            ++p;
        }
    }
    if (found)
    {
        if (index)
            *index = i;
        return p;
    }
    return NULL;
}

s32 String8::IndexOf(char c, u32 start) const
{
    if (m_data == NULL)
        return -1;
    if (start >= m_length)
        return -1;

    const char* p = m_data + start;
    while (*p && *p != c)
        ++p;
    if (*p == '\0')
        return -1;
    else
        return p - m_data;
}

void String8::Replace(char from, char to)
{
    char* p = m_data;
    if (p == NULL)
        return;
    for (; *p; ++p)
    {
        if (*p == from)
            *p = (char)(int)to;
    }
}

void String8::Replace(const char* from, const char* to)
{
    if (m_data == NULL)
        return;

    s32 index = -1;
    s32 start = 0;
    s32 out = 0;
    s32 toLength = strlen(to);
    s32 fromLength = strlen(from);
    s32 added = toLength - fromLength;
    if (!Find(from, 0, &index, 0))
        return;

    Buffer text(m_length + 1);
    text.Resize(m_length + 1);
    do
    {
        if (added > 0)
            text.Resize(added + text.GetSize());
        CopyMemory(text.GetData() + out, m_data + start, index);
        CopyMemory(text.GetData() + out + index, to, toLength);
        start += index + fromLength;
        out += index + toLength;
    } while (start < m_length && Find(from, 0, &index, start));
    CopyMemory(text.GetData() + out, m_data + start, m_length - start + 1);
    Set(text.GetData());
}

// Where the string has c from start on, or -1
inline s32 String8::FindFirst(char c, u32 start) const
{
    if (m_data == NULL)
        return -1;
    if (start >= m_length)
        return -1;

    const char* p = m_data + start;
    while (*p && *p != c)
        ++p;
    if (*p)
        return p - m_data;
    return -1;
}

void String8::Split(Vector<String8>& parts, char separator) const
{
    parts.clear();

    s32 start = 0;
    s32 end;
    while ((end = FindFirst(separator, start)) >= 0)
    {
        parts.push_back(SubString(start, end - start));
        start = end + 1;
    }
    if (start < m_length)
        parts.push_back(SubString(start, m_length - start));
}

inline s32 CompareText(const char* a, const char* b)
{
    s32 difference;
    while ((difference = *a - *b) == 0 && *(const volatile char*)b)
    {
        ++a;
        ++b;
    }
    return difference;
}

bbool String8::operator<(const String8& x) const
{
    const char* a = CStr();
    return CompareText(a, x.CStr()) < 0;
}

String8 String8::SubString(u32 begin, u32 count) const
{
    String8 result;
    u32 size = m_length;
    u32 length = GetSmaller<u32>(size - begin, count);
    if (begin < size)
        result.Set(m_data + begin, length);
    return result;
}

s32 String8::FirstIndexOf(char c, u32 start) const
{
    return FindFirst(c, start);
}

s32 String8::LastIndexOf(char c, s32 start) const
{
    if (m_length == 0 || m_data == NULL)
        return -1;
    if (start == -1)
        start = m_length - 1;

    for (; start >= 0; --start)
    {
        if (c == m_data[start])
            return start;
    }
    return -1;
}

bbool String8::StartsWith(const char* text) const
{
    if (text)
    {
        u32 length = strlen(text);
        if (m_length >= length)
            return memcmp(m_data, text, length) == 0;
    }
    return 0;
}

bbool String8::EndsWith(char c) const
{
    if (c && m_length)
        return m_data[m_length - 1] == c;
    return 0;
}

s32 String8::IndexOf(const char* text, u32 start) const
{
    s32 index;
    if (Find(text, 0, &index, start))
        return index;
    return -1;
}

void StringPool::Release(u32 index)
{
    ScopedLock lock(m_mutex);
    m_released.Add(index);
}

void StringPool::Update()
{
    ScopedLock lock(m_mutex);
    for (u32 i = 0; i < m_released.GetSize(); ++i)
        m_free.Add(u32(m_released[i]));
    m_released.Clear();
}

void String8::UpdateLength()
{
    if (m_data == NULL)
        m_length = 0;
    else
        m_length = GetTextLength(m_data);
}

void String8::SetStatic(char* data, u32 length)
{
    if (!m_static && m_data)
        Release(m_data);
    m_data = data;
    m_capacity = length;
    m_length = length;
    m_static = 1;
}

u32 String8::GetLength(const char* text, u32 max)
{
    u32 length = 0;
    if (text)
    {
        while (length < max && *text)
        {
            ++text;
            ++length;
        }
    }
    return length;
}

// The vectors of strings are made here
template class VectorBase<String8>;

}  // namespace engine
