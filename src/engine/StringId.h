#ifndef ENGINE_STRINGID_H
#define ENGINE_STRINGID_H

#include "String8.h"

namespace engine {

class Archive;

// A number made from a text
class StringId {
public:
    StringId() : m_id(s_invalid) {}
    StringId(u32 id) : m_id(id) {}
    StringId(const char* text);
    StringId(const String8& text);

    static const char* GetTypeName() { return "StringID"; }

    void Set(const char* text, u32 length);

    bbool operator==(const StringId& x) const { return m_id == x.m_id; }
    bbool operator<(const StringId& x) const { return m_id < x.m_id; }
    bbool IsValid() const { return m_id != s_invalid; }
    const u32& Get() const { return m_id; }
    u32 GetValue() const { return m_id; }
    const char* GetText() const;
    void Clear() { m_id = s_invalid; }
    void Serialize(Archive& archive);

    static const u32 s_invalid;
    static const StringId c_invalid;

private:
    u32 m_id;
};

// The number of a text, the same for small and capital letters
u32 GetHash(const char* text);

}  // namespace engine

#endif  // ENGINE_STRINGID_H
