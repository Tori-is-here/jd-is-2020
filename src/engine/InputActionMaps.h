#ifndef ENGINE_INPUT_ACTION_MAPS_H
#define ENGINE_INPUT_ACTION_MAPS_H

#include "InputDevices.h"
#include "ObjectFactory.h"
#include "StringId.h"
#include "Template.h"
#include "Vector.h"

namespace engine {

// What the player does with a controller. All names in this file are guesses

// An action happens when its controls are used in the right way
class InputAction : public FactoryObject {
public:
    static const u32 c_id = 0x5D426A66;

    static bbool IsClassId(u32 id) { return id == c_id; }
    static const char* GetTypeName() { return MakeTypeName(); }
    static const char* MakeTypeName() NEVER_INLINE { return NULL; }

    InputAction() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags) = 0;
    virtual void SerializeMembers(Serializer& serializer, u32 flags) = 0;
    virtual void DestroyInBlock() {}

protected:
    StringId m_id;
    Vector<InputControl> m_controls;
};

// An action with one more value
class InputAction9ED03AF7 : public InputAction {
public:
    static const u32 c_id = 0x9ED03AF7;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return InputAction::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<InputAction9ED03AF7>(); }
    InputAction9ED03AF7() : m_unk14(0) {}
    virtual ~InputAction9ED03AF7() {}
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

protected:
    u32 m_unk14;
};

// The same as its base class, but the game handles it differently
class InputActionC806D517 : public InputAction9ED03AF7 {
public:
    static const u32 c_id = 0xC806D517;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return InputAction9ED03AF7::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<InputActionC806D517>(); }
    InputActionC806D517() NEVER_INLINE {}
    virtual ~InputActionC806D517() {}
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
};

// The same as its base class, but the game handles it differently
class InputAction7C26B061 : public InputAction9ED03AF7 {
public:
    static const u32 c_id = 0x7C26B061;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return InputAction9ED03AF7::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<InputAction7C26B061>(); }
    InputAction7C26B061() NEVER_INLINE {}
    virtual ~InputAction7C26B061() {}
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
};

// An action of one of two types
class InputActionC43E9F13 : public InputAction {
public:
    static const u32 c_id = 0xC43E9F13;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return InputAction::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<InputActionC43E9F13>(); }
    InputActionC43E9F13() : m_type(Type_0) {}
    virtual ~InputActionC43E9F13() {}
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

protected:
    enum Type { Type_0, Type_1 };

    Type m_type;
    Vector<u32> m_unk18;  // not in the file
};

// An action that depends on the time
class InputActionB36DD730 : public InputAction {
public:
    static const u32 c_id = 0xB36DD730;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return InputAction::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<InputActionB36DD730>(); }
    InputActionB36DD730() : m_unk14(0), m_time(0.0), m_unk20(0) {}
    virtual ~InputActionB36DD730() {}
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

protected:
    u32 m_unk14;  // not in the file
    f64 m_time;   // not in the file
    u32 m_unk20;
};

// The actions that are possible at the same time
class InputActionMap {
public:
    static const char* GetTypeName() { return NULL; }

    InputActionMap() : m_unk8(0), m_unkC(""), m_unk10(""), m_inBlock(0) {}
    virtual ~InputActionMap();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    void SetInBlock() { m_inBlock = 1; }

private:
    StringId m_id;
    u32 m_unk8;
    StringId m_unkC;
    StringId m_unk10;
    bbool m_inBlock;  // the actions aren't allocated one by one
    Vector<InputAction*> m_actions;
};

// The file with all actions
class InputActionMaps_Template : public SharedTemplate {
public:
    static const u32 c_id = 0x3ABE1DA8;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    InputActionMaps_Template() : m_unk30(0) {}
    virtual ~InputActionMaps_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<InputActionMaps_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void SetInBlock();

private:
    s32 m_unk30;
    Vector<InputActionMap> m_maps;
};

}  // namespace engine

#endif  // ENGINE_INPUT_ACTION_MAPS_H
