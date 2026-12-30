#ifndef ENGINE_UI_TEXT_MANAGER_H
#define ENGINE_UI_TEXT_MANAGER_H

#include "GameEvent.h"
#include "Map.h"
#include "Template.h"

namespace engine {

// How the texts look. The names of the classes are known from their ids. Most
// other names are guesses
class UITextManager_Template : public SharedTemplate {
public:
    static const u32 c_id = 0xAA368C44;

    struct Style {
        Style() : m_unk1C(0.0f) {}

        static const char* GetTypeName();

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        StringId m_id;
        Path m_font;
        f32 m_unk1C;
    };

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    UITextManager_Template() {}
    virtual ~UITextManager_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<UITextManager_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    Style* Find(StringId id);

private:
    Vector<Style> m_styles;
};

struct FontEffect;
class FontEffectList_Template;

class UITextManager : public EventListener {
public:
    UITextManager();
    virtual ~UITextManager();

    virtual void ReceiveEvent(GameEvent* event) {}
    virtual String8 GetListenerName() { return "UITextManager"; }

    void Init();
    String8& GetText(u32 id);
    UITextManager_Template::Style* FindStyle(StringId id);
    FontEffect* FindEffect(StringId id);

private:
    UITextManager_Template* m_template;
    Path m_path;
    FontEffectList_Template* m_effects;
    Path m_effectsPath;
    Map<u32, String8> m_texts;
};

// An effect that a text can have, such as an outline or a shadow
struct FontEffect {
    struct Unk38 {
        Unk38() : m_unk0(1.0f), m_unk4(1.0f), m_unk8(0.0f) {}

        f32 m_unk0;
        f32 m_unk4;
        f32 m_unk8;
    };

    enum Type { Type_0, Type_1, Type_2, Type_3, Type_4, Type_5, Type_6 };

    FontEffect()
    {
        m_unk8 = 0.0f;
        m_unkC = 0.0f;
        m_unk10 = -1.0f;
        m_unk14 = -1.0f;
        m_unk18 = 1.0f;
        m_unk1C = 1.0f;
        m_unk20 = 0;
        m_unk24 = 0.0f;
        m_unk28 = 0.0f;
        m_unk2C = 0.0f;
        m_unk34 = 0.0f;
        m_unk30 = 0.0f;
        m_type = Type_0;
    }

    static const char* GetTypeName() { return NULL; }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    bbool HasId(StringId id) const { return m_id == id; }

    StringId m_id;
    Type m_type;
    f32 m_unk8;
    f32 m_unkC;
    f32 m_unk10;
    f32 m_unk14;
    f32 m_unk18;
    f32 m_unk1C;
    s32 m_unk20;
    f32 m_unk24;
    f32 m_unk28;
    f32 m_unk2C;
    f32 m_unk30;
    f32 m_unk34;
    Unk38 m_unk38;
    Unk38 m_unk44;
    Unk38 m_unk50;
    Unk38 m_unk5C;
};

class FontEffectList_Template : public SharedTemplate {
public:
    static const u32 c_id = 0x5261948B;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    FontEffectList_Template() {}
    virtual ~FontEffectList_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<FontEffectList_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    FontEffect* Find(StringId id);

private:
    Vector<FontEffect> m_effects;
};

}  // namespace engine

#endif  // ENGINE_UI_TEXT_MANAGER_H
