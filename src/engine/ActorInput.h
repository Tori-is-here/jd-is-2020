#ifndef ENGINE_ACTOR_INPUT_H
#define ENGINE_ACTOR_INPUT_H

#include "StringId.h"
#include "Vector.h"

namespace engine {

class Serializer;

// A value that the game can change by its name
class ActorInput {
public:
    enum Type {
        Type_Float,
        Type_Uint,
        Type_None
    };

    // What the file says about it
    class Description {
    public:
        Description() : m_type(Type_None) {}

        static const char* GetTypeName();

        void Serialize(Serializer& serializer, u32 flags);

        u32 m_type;  // a Type
        StringId m_name;
    };

    ActorInput() { m_type = Type_None; }

    void SetType(u32 type)
    {
        m_type = type;
        Reset();
    }
    void Reset()
    {
        if (m_type == Type_Float)
            m_float = 0.0f;
        else
            m_uint = 0;
    }
    void Init(const Description& x)
    {
        m_name = x.m_name;
        m_type = x.m_type;
        Reset();
        if (x.m_type == Type_Float)
            m_float = 0.0f;
        else
            m_uint = 0;
    }

    f32 GetFloat() const
    {
        f32 result = 0.0f;
        if (m_type == Type_Float)
            result = m_float;
        return result;
    }

    u32 m_type;  // a Type
    StringId m_name;
    union {
        f32 m_float;
        u32 m_uint;
    };
};

// Makes a number from an input
class InputFunction {
public:
    enum Flag {
        Flag_Wrap = 0x1,
        Flag_Positive = 0x2,
        Flag_Speed = 0x4,  // the result is what is added in one second
        Flag_Sine = 0x8
    };

    static const char* GetTypeName();

    InputFunction();

    bbool IsUsed() const { return m_input.IsValid(); }
    const StringId& GetInput() const { return m_input; }
    f32 Get(const Vector<ActorInput>& inputs, f32 value, f32 time) const;

    void Serialize(Serializer& serializer, u32 flags);

private:
    StringId m_input;
    mutable u32 m_index;  // of the input, or -1 if it isn't known yet
    f32 m_offset;
    f32 m_scale;
    f32 m_min;
    f32 m_max;
    u8 m_flags;
};

}  // namespace engine

#endif  // ENGINE_ACTOR_INPUT_H
