// The game was made with a limit on how deep functions are inlined
#pragma inline_depth(5)

#include "StringReplacer.h"

namespace engine {

void StringReplacer::Set(const String8& text, const String8& replacement)
{
    if (!text.IsEmpty())
        m_texts[text] = replacement;
}

void StringReplacer::Replace(String8& x) const
{
    Texts::ConstIterator end = m_texts.GetEnd();
    for (Texts::ConstIterator i = m_texts.GetBegin(); i != end; ++i)
        x.Replace(i->m_first.CStr(), i->m_second.CStr());
}

StringReplacer::~StringReplacer() {}

void StringReplacer::Add(const StringReplacer& x)
{
    Texts::ConstIterator end = x.m_texts.GetEnd();
    for (Texts::ConstIterator i = x.m_texts.GetBegin(); i != end; ++i)
        m_texts[i->m_first] = i->m_second;
}

}  // namespace engine
