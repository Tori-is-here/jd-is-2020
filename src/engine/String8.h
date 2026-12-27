#ifndef ENGINE_STRING8_H
#define ENGINE_STRING8_H

#include "EngineTypes.h"

namespace engine {

// The engine's string of 8-bit characters
class String8 {
public:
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
    ~String8()
    {
        if (!m_static)
            Release(m_data);
        Init();
    }

    String8& operator=(const String8& x)
    {
        Set(x);
        return *this;
    }
    String8& operator+=(const char* text);

    char operator[](u32 i) const { return m_data[i]; }
    u32 GetLength() const { return m_length; }
    bbool IsEmpty() const { return m_data == NULL || *m_data == '\0'; }
    void Clear()
    {
        if (m_data)
            *m_data = '\0';
        m_length = 0;
    }

    void Set(const char* text);
    void Set(const String8& x);
    void SetFormat(const char* format, ...);
    const char* CStr() const;
    void ToUpper();
    bbool Equals(const char* text) const;
    bbool Equals(const String8& x, bbool ignoreCase) const;
    s32 ToS32() const;
    u32 ToU32() const;
    f32 ToF32() const;

private:
    void Init()
    {
        m_memoryId = 0x7F;
        m_data = NULL;
        m_unk4 = 0;
        m_unk8 = 0;
        m_length = 0;
        m_static = 0;
    }
    void Release(char* data);

    char* m_data;
    u16 m_unk4;
    u16 m_length;
    u16 m_memoryId : 7;
    u16 m_unk8 : 8;
    u16 m_static : 1;  // the characters aren't the string's own
};

String8 operator+(const String8& a, const String8& b);

}  // namespace engine

#endif  // ENGINE_STRING8_H
