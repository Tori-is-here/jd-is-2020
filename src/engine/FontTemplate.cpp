#include "FontTemplate.h"

#include "Engine.h"
#include "ResourceManager.h"
#include "ResourceSet.h"
#include "Serializer.h"
#include "Utf8.h"

#include <stdio.h>

namespace engine {

const char* FontTemplate::Info::GetTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

const char* FontTemplate::Common::GetTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

const char* FontTemplate::Page::GetTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

const char* FontTemplate::Character::GetTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

inline void FontTemplate::Info::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

inline void FontTemplate::Common::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

inline void FontTemplate::Page::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

inline void FontTemplate::Character::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}


void FontTemplate::Info::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeString(NULL, m_face);
    serializer.SerializeS32(NULL, m_size);
    serializer.SerializeS32(NULL, m_bold);
    serializer.SerializeS32(NULL, m_italic);
    serializer.SerializeString(NULL, m_charset);
    serializer.SerializeS32(NULL, m_unicode);
    serializer.SerializeS32(NULL, m_stretchHeight);
    serializer.SerializeS32(NULL, m_smooth);
    serializer.SerializeS32(NULL, m_antiAliasing);
    serializer.SerializeU32(NULL, m_paddingUp);
    serializer.SerializeU32(NULL, m_paddingRight);
    serializer.SerializeU32(NULL, m_paddingDown);
    serializer.SerializeU32(NULL, m_paddingLeft);
    serializer.SerializeU32(NULL, m_spacingX);
    serializer.SerializeU32(NULL, m_spacingY);
    serializer.SerializeU32(NULL, m_outline);
}

inline void FontTemplate::Common::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeS32(NULL, m_lineHeight);
    serializer.SerializeS32(NULL, m_base);
    serializer.SerializeS32(NULL, m_width);
    serializer.SerializeS32(NULL, m_height);
}

inline void FontTemplate::Page::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeS32(NULL, m_id);
    serializer.SerializePath(NULL, m_file);
}

inline void FontTemplate::Character::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeS32(NULL, m_id);
    serializer.SerializeS32(NULL, m_x);
    serializer.SerializeS32(NULL, m_y);
    serializer.SerializeS32(NULL, m_width);
    serializer.SerializeS32(NULL, m_height);
    serializer.SerializeS32(NULL, m_offsetX);
    serializer.SerializeS32(NULL, m_offsetY);
    serializer.SerializeS32(NULL, m_advance);
    serializer.SerializeS32(NULL, m_page);
    serializer.SerializeS32(NULL, m_channel);
}

void FontTemplate::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FontTemplate::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_info, flags);
    SerializeMember(serializer, m_common, flags);
    SerializeVector(serializer, m_pages, flags);
    SerializeVector(serializer, m_characters, flags);
}

bbool FontTemplate::Load(bbool unk)
{
    MakeResourceSet(unk);
    m_resourceSet->StartLoading();
    u32 id;
    u32 offset;
    u32 previous = 0;
    s32 last = -1;
    for (Vector<Character>::Iterator i = m_characters.begin(); i != m_characters.end(); ++i)
    {
        id = i->m_id;
        offset = id - (i - m_characters.begin());
        if (offset > previous)
        {
            m_ranges.push_back(Range(id, offset));
            ++last;
        }
        else
            m_ranges[last] = Range(id, offset);
        previous = offset;
        m_indices.Insert(i->m_id, i - m_characters.begin());
    }
    for (Vector<Page>::Iterator i = m_pages.begin(); i != m_pages.end(); ++i)
    {
        Path directory = m_path.GetDirectory();
        Path file(i->m_file);
        if (!file.GetDepth())
            i->m_file = directory + file;
        m_textures.push_back(LoadTexture(0, i->m_file));
    }
    m_whiteTexture = LoadTexture(0, GetUnk300()->m_paths.Find("whitetexture"));
    return 1;
}

void FontTemplate::Unload(bbool unk)
{
    m_resourceSet->StopLoading();
    RemoveResourceSet(unk);
}

f32 FontTemplate::GetWidth(const String8& text, char sample, char first, char last) const
{
    f32 width = 0.0f;
    const char* p = text.CStr();
    f32 fixedWidth = 0.0f;
    if (sample)
    {
        const Character* character = FindCharacter(sample);
        if (character)
            fixedWidth = character->m_advance;
    }
    while (*p)
    {
        s32 code = ReadCharacter(p);
        const Character* character = FindCharacter(code);
        if (character)
        {
            if (0.0f != fixedWidth && code >= first && (!last || code <= last))
                width += fixedWidth + m_info.m_outline;
            else
            {
                f32 outline = m_info.m_outline;
                width += character->m_advance + outline;
            }
        }
    }
    return width;
}

f32 FontTemplate::GetWidth(const String8& text, f32 size, char sample, char first, char last) const
{
    f32 width = GetWidth(text, sample, first, last);
    return width * GetScale(size);
}

f32 FontTemplate::GetScale(f32 size) const { return size < 0.0f ? 1.0f : size / m_common.m_lineHeight; }

f32 FontTemplate::GetLineHeight(f32 size) const { return m_common.m_lineHeight * GetScale(size); }

const FontTemplate::Character* FontTemplate::FindCharacter(s32 code) const
{
    if (code < ' ')
        return NULL;
    for (u32 i = 0; i < m_ranges.size(); ++i)
    {
        if (u32(code) <= m_ranges[i].m_last)
        {
            u32 index = code - m_ranges[i].m_offset;
            if (index < m_characters.size())
                return &m_characters[index];
            break;
        }
    }
    const u32* index = m_indices.Find(code < ' ' ? code : '?');
    return index ? &m_characters[*index] : NULL;
}

u32 FontTemplate::GetFittingLength(f32 width, const String8& text, const String8& end) const
{
    f32 endWidth = GetWidth(end, 0, 0, 0);
    String8 part(text);
    f32 partWidth = GetWidth(part, 0, 0, 0);
    while (partWidth > width)
    {
        part.Truncate(part.GetLength() - 1);
        partWidth = GetWidth(part, 0, 0, 0);
    }
    if (part.GetLength() < text.GetLength())
    {
        while (partWidth + endWidth > width)
        {
            part.Truncate(part.GetLength() - 1);
            partWidth = GetWidth(part, 0, 0, 0);
        }
    }
    return part.GetLength();
}

// The constructor is too large to be inlined into other functions
#pragma inline_max_size(450)

}  // namespace engine
