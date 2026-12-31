#ifndef ENGINE_STRING8_H
#define ENGINE_STRING8_H

#include "EngineTypes.h"

#include <stdarg.h>
#include <string.h>

namespace engine {

template <class T>
class Vector;
template <class T, u32 N, u32 Id>
class SmallVector;
class Archive;

// The engine's string of 8-bit characters. Short strings that are on the stack
// take their memory from a pool of the thread
class String8 {
public:
    typedef SmallVector<char, 1, 5> Buffer;

    static void CreatePools();
    static void DestroyPools();
    static void UpdatePool();

    static const String8 c_empty;

    String8() ALWAYS_INLINE { Init(); }
    String8(const char* text)
    {
        Init();
        Set(text);
    }
    String8(const String8& x)
    {
        Init();
        Set(x);
    }
    ~String8() { Free(); }

    String8& operator=(const String8& x)
    {
        Set(x);
        return *this;
    }
    void operator+=(char c);
    void operator+=(const String8& x);
    void operator+=(const char* text);

    bbool operator<(const String8& x) const;
    bbool operator==(const String8& x) const
    {
        if (IsEmpty())
            return x.IsEmpty();
        if (m_length != x.m_length)
            return 0;
        return memcmp(m_data, x.CStr(), m_length) == 0;
    }

    bbool operator!=(const String8& x) const { return !IsSame(x); }
    // The same as operator==, but the length is read only once
    bbool IsSame(const String8& x) const
    {
        if (IsEmpty())
            return x.IsEmpty();
        u32 other = x.m_length;
        u32 length = m_length;
        if (length != other)
            return 0;
        return memcmp(m_data, x.CStr(), length) == 0;
    }

    char operator[](u32 i) const { return m_data[i]; }
    char* GetData() { return m_data; }
    u32 GetLength() const { return m_length; }
    bbool IsEmpty() const { return m_data == NULL || *m_data == '\0'; }
    void Clear()
    {
        if (m_data)
            *m_data = '\0';
        m_length = 0;
    }

    String8& TrimLeft();
    String8& TrimRight();
    void Serialize(Archive& archive);
    void Truncate(u32 length);
    void Set(const String8& x, u32 begin, u32 end);
    static bbool IsAscii(const char* text);
    void SetFormat(const char* format, ...);
    void SetFormatV(const char* format, va_list args);
    void Set(const String8& x);
    void Set(const char* text);
    void Set(const char* text, u32 length);
    String8& ToLower();
    String8& ToUpper();
    bbool Equals(const String8& x, bbool ignoreCase) const;
    bbool Equals(const char* text) const;
    const char* CStr() const;

    bbool ToBool() const;
    s32 ToS32() const;
    u32 ToU32() const;
    s64 ToS64() const;
    u64 ToU64() const;
    bbool IsHex() const;
    f32 ToF32() const;
    f64 ToF64() const;
    void SetS32(s32 x);
    void SetU32(u32 x);
    void SetS64(s64 x);
    void SetU64(u64 x);
    void SetF32(f32 x);

    u32 CopyTo(char* to, u32 size) const;
    const char* Find(char c, bbool fromEnd, s32* index) const;
    const char* Find(const char* text, bbool fromEnd, s32* index, u32 start) const;
    s32 IndexOf(char c, u32 start) const;
    void Replace(char from, char to);
    void Replace(const char* from, const char* to);
    void Split(Vector<String8>& parts, char separator) const;
    String8 SubString(u32 begin, u32 count) const;
    s32 FirstIndexOf(char c, u32 start) const;
    s32 LastIndexOf(char c, s32 start) const;
    bbool StartsWith(const char* text) const;
    bbool EndsWith(char c) const;
    s32 IndexOf(const char* text, u32 start) const;
    void UpdateLength();
    void SetStatic(char* data, u32 length);

private:
    static const u32 c_noPool = 0x7F;

    void Init()
    {
        m_poolIndex = c_noPool;
        m_data = NULL;
        m_capacity = 0;
        m_thread = 0;
        m_length = 0;
        m_static = 0;
    }
    u32 GetPoolIndex() const { return m_poolIndex; }
    s32 FindFirst(char c, u32 start) const;
    void AllocateText(u32 length);
    void ReturnText(u32 index, bbool clear);
    bbool AllocateFromPool();
    void Reserve(u32 length, bbool clear);
    // Gives back the characters
    void Free() ALWAYS_INLINE
    {
        if (!m_static)
            Release(m_data);
        Init();
    }
    void Release(char* data);

    static u32 GetLength(const char* text, u32 max);

    char* m_data;
    u16 m_capacity;
    u16 m_length;
    u16 m_poolIndex : 7;  // which of the pool's texts it has
    u16 m_thread : 8;     // whose pool it is
    u16 m_static : 1;     // the characters aren't the string's own
};

String8 operator+(const String8& a, const String8& b);

}  // namespace engine

#endif  // ENGINE_STRING8_H
