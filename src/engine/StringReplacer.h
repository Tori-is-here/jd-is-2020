#ifndef ENGINE_STRING_REPLACER_H
#define ENGINE_STRING_REPLACER_H

#include "Map.h"
#include "String8.h"

namespace engine {

// Texts, and what they are replaced with in a string
class StringReplacer {
public:
    ~StringReplacer();

    void Set(const String8& text, const String8& replacement);
    void Replace(String8& x) const;
    void Add(const StringReplacer& x);

private:
    typedef Map<String8, String8> Texts;

    Texts m_texts;
};

}  // namespace engine

#endif  // ENGINE_STRING_REPLACER_H
