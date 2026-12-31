#include "ActorInput.h"

#include "FloatMath.h"
#include "Serializer.h"

namespace engine {

void InputWeight::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputWeight::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_weight);
    SerializeMember(serializer, m_function, flags);
}

inline const char* ActorInput::GetTypeName() { return NULL; }

void ActorInput::Description::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ActorInput::Description::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    serializer.BeginEnum(NULL, m_type);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_Float, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_Uint, NULL);
    serializer.EndEnum();
}

inline void ActorInput::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    serializer.BeginEnum(NULL, m_type);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_Float, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_Uint, NULL);
    serializer.EndEnum();
}

inline void ActorInput::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputCriterionTemplate::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputCriterionTemplate::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_input);
    serializer.SerializeId(NULL, m_operator);
    serializer.SerializeF32(NULL, m_value);
    serializer.SerializeS32(NULL, m_isOr);
}

void InputCriterion::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputCriterion::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_index);
    SerializeMember(serializer, m_value, flags);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_operator));
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Operator_Less, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Operator_LessEqual, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Operator_Greater, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Operator_GreaterEqual, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Operator_Equal, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Operator_NotEqual, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Operator_And, NULL);
    serializer.EndEnum();
    serializer.SerializeS32(NULL, m_isOr);
}

void InputCriterion::Init(const InputCriterionTemplate& x, const Vector<ActorInput>& inputs)
{
    if (x.m_operator == StringId(0x8B2DF96C))  // <
        m_operator = Operator_Less;
    else if (x.m_operator == StringId(0x15285401))  // <=
        m_operator = Operator_LessEqual;
    else if (x.m_operator == StringId(0x8CAECE26))  // >
        m_operator = Operator_Greater;
    else if (x.m_operator == StringId(0x4D07B33F))  // >=
        m_operator = Operator_GreaterEqual;
    else if (x.m_operator == StringId(0x158D0FAF))  // ==
        m_operator = Operator_Equal;
    else if (x.m_operator == StringId(0x0FB9AE83))  // !=
        m_operator = Operator_NotEqual;
    else if (x.m_operator == StringId(0x2166158F))  // &
        m_operator = Operator_And;

    u32 count = inputs.size();
    m_index = -1;
    for (u32 i = 0; i < count; ++i)
    {
        if (inputs[i].m_name == x.m_input)
        {
            m_index = i;
            break;
        }
    }
    if (m_index != -1)
    {
        const ActorInput& input = inputs[m_index];
        m_value.SetType(input.m_type);
        m_value.m_name = x.m_input;
        m_isOr = x.m_isOr;
        if (input.m_type == ActorInput::Type_Float)
            m_value.m_float = x.m_value;
        else
            m_value.m_uint = u32(x.m_value);
    }
}

bbool InputCriterion::AreMet(const Vector<InputCriterion>& criteria, const Vector<ActorInput>& inputs)
{
    bbool result = criteria.size() == 0;
    const InputCriterion* end = criteria.end();
    for (const InputCriterion* i = criteria.begin(); i != end; ++i)
    {
        result = i->IsMet(inputs);
        if (!result)
        {
            if (!i->m_isOr)
                break;
        }
        else if (i->m_isOr)
        {
            break;
        }
    }
    return result;
}

void InputFunction::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputFunction::SerializeMembers(Serializer& serializer, u32 flags)
{
    bbool wraps = m_flags & Flag_Wrap;
    bbool isPositive = m_flags & Flag_Positive;
    bbool isSpeed = m_flags & Flag_Speed;
    bbool isSine = m_flags & Flag_Sine;
    serializer.SerializeId(NULL, m_input);
    serializer.SerializeF32(NULL, m_inputMin);
    serializer.SerializeF32(NULL, m_inputMax);
    serializer.SerializeF32(NULL, m_min);
    serializer.SerializeF32(NULL, m_max);
    serializer.SerializeS32(NULL, wraps);
    serializer.SerializeS32(NULL, isPositive);
    serializer.SerializeS32(NULL, isSpeed);
    serializer.SerializeS32(NULL, isSine);
    m_flags = 0;
    if (wraps)
        m_flags |= Flag_Wrap;
    if (isPositive)
        m_flags |= Flag_Positive;
    if (isSpeed)
        m_flags |= Flag_Speed;
    if (isSine)
        m_flags |= Flag_Sine;
}

InputFunction::InputFunction() : m_index(-1), m_inputMin(0.0f), m_inputMax(1.0f), m_min(0.0f), m_max(1.0f), m_flags(0) {}

f32 InputFunction::Get(const Vector<ActorInput>& inputs, f32 value, f32 time) const
{
    if (m_index == -1)
    {
        u32 count = inputs.size();
        for (u32 i = 0; i < count; ++i)
        {
            if (inputs[i].m_name == m_input)
            {
                m_index = i;
                break;
            }
        }
    }
    if (m_index == -1)
        return 0.0f;

    const ActorInput& input = inputs[m_index];
    f32 max = m_inputMax;
    f32 min = m_inputMin;
    f32 x;
    if (input.m_type == ActorInput::Type_Float)
    {
        x = input.m_float;
    }
    else
    {
        u32 value = 0;
        if (static_cast<s32>(input.m_type) == ActorInput::Type_Uint)
            value = input.m_uint;
        x = f32(value);
    }
    if (m_flags & Flag_Sine)
    {
        if (m_inputMax)
            x = Sin(x * m_inputMax + m_inputMin);
        else
            x = Sin(x + m_inputMin);
        max = 1.0f;
        min = m_flags & Flag_Positive ? 0.0f : -1.0f;
    }
    if (max == min)
        return min;

    if (m_flags & Flag_Positive)
        x = AbsSingle(x);
    f32 length = max - min;
    x -= min;
    if (m_flags & Flag_Wrap && x > length)
        x = Modulo(x, length);
    f32 result = Mix(m_min, m_max, Clamp(x / length, 0.0f, 1.0f));
    if (m_flags & Flag_Speed)
        result = result * time + value;
    return result;
}

}  // namespace engine
