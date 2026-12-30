#ifndef ENGINE_CONTEXT_ICONS_MANAGER_H
#define ENGINE_CONTEXT_ICONS_MANAGER_H

#include "LocalisationId.h"
#include "StringVector.h"
#include "Template.h"

namespace engine {

// The texts and pictures that show what a button does at the moment. The name of
// the class is known from its id. Most other names are guesses
class ContextIconsManager_Template : public SharedTemplate {
public:
    static const u32 c_id = 0x206358DA;

    // The pictures of the buttons of one controller
    struct Icons {
        static const char* GetTypeName();
        static const char* MakeTypeName();

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        Vector<String8> m_names;
    };

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    ContextIconsManager_Template();
    virtual ~ContextIconsManager_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<ContextIconsManager_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    const String8& GetIcon(u32 controller, s32 button) const { return m_icons[controller].m_names[button]; }

private:
    StringId m_unk30;
    Vector<LocalisationId> m_texts;
    Vector<Icons> m_icons;
};

class ContextIconsManager {
public:
    enum { c_controllers = 8, c_buttons = 4 };

    ContextIconsManager();
    ~ContextIconsManager();

    void Init();
    void Update();
    const String8& GetIcon(u32 controller, s32 button) const;

private:
    bbool IsChanged() const;
    void Refresh();

    ContextIconsManager_Template* m_template;
    Path m_path;
    s32 m_unk1C;
    s32 m_unk20;
    s32 m_unk24;
    s32 m_unk28;
    u32 m_unk2C;
    u32 m_unk30;
};

}  // namespace engine

#endif  // ENGINE_CONTEXT_ICONS_MANAGER_H
