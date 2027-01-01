#ifndef ENGINE_FONT_TEMPLATE_H
#define ENGINE_FONT_TEMPLATE_H

#include "HashMap.h"
#include "Template.h"

namespace engine {

// A font, whose characters are parts of textures. It has the values of the
// files that the program BMFont makes
class FontTemplate : public SharedTemplate {
public:
    static const u32 c_id = 0x433A0C96;

    struct Info {
        static const char* GetTypeName();

        Info()
            : m_size(0), m_bold(0), m_italic(0), m_unicode(0), m_stretchHeight(0), m_smooth(0), m_antiAliasing(0),
              m_paddingUp(0), m_paddingRight(0), m_paddingDown(0), m_paddingLeft(0), m_spacingX(0), m_spacingY(0),
              m_outline(0)
        {
        }

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        String8 m_face;
        s32 m_size;
        s32 m_bold;
        s32 m_italic;
        String8 m_charset;
        s32 m_unicode;
        s32 m_stretchHeight;
        s32 m_smooth;
        s32 m_antiAliasing;
        u32 m_paddingUp;
        u32 m_paddingRight;
        u32 m_paddingDown;
        u32 m_paddingLeft;
        u32 m_spacingX;
        u32 m_spacingY;
        u32 m_outline;
    };

    struct Common {
        static const char* GetTypeName();

        Common() : m_lineHeight(0), m_base(0), m_width(0), m_height(0) {}

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        s32 m_lineHeight;
        s32 m_base;
        s32 m_width;  // of the textures
        s32 m_height;
    };

    // One of the textures
    struct Page {
        static const char* GetTypeName();

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        s32 m_id;
        Path m_file;
    };

    struct Character {
        static const char* GetTypeName();

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        s32 m_id;
        s32 m_x;
        s32 m_y;
        s32 m_width;
        s32 m_height;
        s32 m_offsetX;
        s32 m_offsetY;
        s32 m_advance;
        s32 m_page;
        s32 m_channel;
    };

    // Characters whose ids follow each other
    struct Range {
        Range(u32 last, u32 offset) : m_last(last), m_offset(offset) {}

        u32 m_last;
        u32 m_offset;  // from the index to the id
    };

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<FontTemplate>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);
    virtual ~FontTemplate() {}

    // The characters from first to last get the width of the sample, so that
    // for example digits don't move
    f32 GetWidth(const String8& text, char sample, char first, char last) const;
    f32 GetWidth(const String8& text, f32 size, char sample, char first, char last) const;
    f32 GetScale(f32 size) const;
    f32 GetLineHeight(f32 size) const;
    const Character* FindCharacter(s32 code) const;
    // How much of the text there is space for when the end is added to it
    u32 GetFittingLength(f32 width, const String8& text, const String8& end) const;

    const Info& GetInfo() const { return m_info; }
    const Common& GetCommon() const { return m_common; }
    u32 GetTextureCount() const { return m_textures.size(); }
    Texture* GetTexture(u32 i) const { return m_textures[i].Get(); }

private:
    Info m_info;
    Common m_common;
    Vector<Page> m_pages;
    Vector<Character> m_characters;
    Vector<TextureReference> m_textures;
    HashMap<u32> m_indices;  // of the characters
    Vector<Range> m_ranges;
    TextureReference m_whiteTexture;
};

}  // namespace engine

#endif  // ENGINE_FONT_TEMPLATE_H
