#ifndef ENGINE_INPUT_DEVICES_H
#define ENGINE_INPUT_DEVICES_H

#include "StringId.h"
#include "Template.h"
#include "Variant.h"
#include "Vector.h"

namespace engine {

class Serializer;

// What a control of a controller has to do. All names in this file are guesses
struct InputControl {
    enum Query { Query_0, Query_1, Query_2, Query_3, Query_4, Query_5 };

    static const char* GetTypeName() { return MakeTypeName(); }
    static const char* MakeTypeName() NEVER_INLINE { return NULL; }

    InputControl() : m_query(Query_0) {}

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    StringId m_control;
    Query m_query;
    Vector<Variant> m_values;
};

// Several controls together that make one new control
struct InputCombination {
    enum Type { Type_0, Type_1, Type_2 };

    static const char* GetTypeName() { return NULL; }

    InputCombination() : m_type(Type_0), m_time(0), m_result(""), m_unk10(-1), m_unk18(-1) {}

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    StringId m_id;
    Type m_type;
    s32 m_time;
    StringId m_result;
    u64 m_unk10;
    s32 m_unk18;
    Vector<InputControl> m_controls;
    Vector<u64> m_times;  // of each control
};

// One kind of controller
struct InputDevice {
    static const char* GetTypeName() { return MakeTypeName(); }
    static const char* MakeTypeName() NEVER_INLINE { return NULL; }

    InputDevice() : m_name("") {}

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    StringId m_name;
    Vector<InputControl> m_controls;
    Vector<InputCombination> m_combinations;
};

// The kinds of controllers that the game knows
class InputDevices_Template : public SharedTemplate {
public:
    static const u32 c_id = 0x3F02688E;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    InputDevices_Template() {}
    virtual ~InputDevices_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<InputDevices_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    const Vector<InputDevice>& GetDevices() const { return m_devices; }

private:
    Vector<InputDevice> m_devices;
};

}  // namespace engine

#endif  // ENGINE_INPUT_DEVICES_H
