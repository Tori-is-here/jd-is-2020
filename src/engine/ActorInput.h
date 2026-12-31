#ifndef ENGINE_ACTOR_INPUT_H
#define ENGINE_ACTOR_INPUT_H

#include "StringId.h"
#include "Vector.h"

namespace engine {

class Serializer;

// A value that the game can change by its name
class ActorInput {
public:
    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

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
        void SerializeMembers(Serializer& serializer, u32 flags);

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
    void SerializeMembers(Serializer& serializer, u32 flags);

private:
    StringId m_input;
    mutable u32 m_index;  // of the input, or -1 if it isn't known yet
    f32 m_inputMin;       // for a sine, this is added to the input
    f32 m_inputMax;       // for a sine, the input is multiplied by it
    f32 m_min;
    f32 m_max;
    u8 m_flags;
};

// How much there is of something, which can depend on an input
struct InputWeight {
    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    f32 m_weight;
    InputFunction m_function;
};

// Compares an input with a number. This is what the file says about it
class InputCriterionTemplate {
public:
    InputCriterionTemplate() : m_value(0.0f), m_isOr(0) {}

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    StringId m_input;
    StringId m_operator;  // as in C
    f32 m_value;
    bbool m_isOr;
};

class InputCriterion {
public:
    enum Operator {
        Operator_None,
        Operator_Less,
        Operator_LessEqual,
        Operator_Greater,
        Operator_GreaterEqual,
        Operator_Equal,
        Operator_NotEqual,
        Operator_And
    };

    InputCriterion() : m_index(-1), m_operator(Operator_None), m_isOr(0) {}

    static const char* GetTypeName();

    // From left to right, and the last one decides if none before it does. No
    // criteria are always met
    static bbool AreMet(const Vector<InputCriterion>& criteria, const Vector<ActorInput>& inputs);

    void Init(const InputCriterionTemplate& x, const Vector<ActorInput>& inputs);
    bbool IsMet(const Vector<ActorInput>& inputs) const
    {
        const ActorInput& input = inputs[m_index];
        switch (m_operator)
        {
            case Operator_Less:
                return IsLess(input);
            case Operator_LessEqual:
                return IsLessEqual(input);
            case Operator_Greater:
                return IsGreater(input);
            case Operator_GreaterEqual:
                return IsGreaterEqual(input);
            case Operator_Equal:
                return IsEqual(input);
            case Operator_NotEqual:
                return !IsEqual(input);
            case Operator_And:
                return HasBit(input);
            default:
                return 0;
        }
    }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

private:
    bbool IsLess(const ActorInput& x) const { return x.m_type == ActorInput::Type_Float ? x.m_float < m_value.m_float : x.m_uint < m_value.m_uint; }
    bbool IsLessEqual(const ActorInput& x) const { return x.m_type == ActorInput::Type_Float ? x.m_float <= m_value.m_float : x.m_uint <= m_value.m_uint; }
    bbool IsGreater(const ActorInput& x) const { return x.m_type == ActorInput::Type_Float ? x.m_float > m_value.m_float : x.m_uint > m_value.m_uint; }
    bbool IsGreaterEqual(const ActorInput& x) const { return x.m_type == ActorInput::Type_Float ? x.m_float >= m_value.m_float : x.m_uint >= m_value.m_uint; }
    bbool IsEqual(const ActorInput& x) const { return x.m_type == ActorInput::Type_Float ? x.m_float == m_value.m_float : x.m_uint == m_value.m_uint; }
    bbool HasBit(const ActorInput& x) const { return x.m_type == ActorInput::Type_Float ? 0 : (x.m_uint & m_value.m_uint) != 0; }

    u32 m_index;         // of the input, or -1 if there is none with this name
    ActorInput m_value;  // has the name and the type of the input
    Operator m_operator;
    bbool m_isOr;        // if it is met, the next ones don't matter
};

}  // namespace engine

#endif  // ENGINE_ACTOR_INPUT_H
