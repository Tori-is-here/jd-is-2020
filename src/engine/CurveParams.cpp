#include "CurveParams.h"

#include <math.h>

namespace engine {

void BaseCurveParams::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BaseCurveParams::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_inputOffset);
    serializer.SerializeF32(NULL, m_outputOffset);
    serializer.SerializeF32(NULL, m_inputScale);
    serializer.SerializeF32(NULL, m_outputScale);
    serializer.SerializeF32(NULL, m_minInput);
    serializer.SerializeF32(NULL, m_maxInput);
    serializer.SerializeF32(NULL, m_minOutput);
    serializer.SerializeF32(NULL, m_maxOutput);
    serializer.SerializeS32(NULL, m_repeats);
}

BaseCurveParams::BaseCurveParams()
{
    m_inputOffset = 0.0f;
    m_outputOffset = 0.0f;
    m_inputScale = 1.0f;
    m_outputScale = 1.0f;
    m_minInput = 0.0f;
    m_maxInput = 1.0f;
    m_minOutput = 0.0f;
    m_maxOutput = 1.0f;
    m_repeats = 0;
    m_isInverted = 0;
}

inline s32 DivideRoundDown(f32 x, f32 y)
{
    s32 result = x / y;
    return x >= 0.0f ? result : result - 1;
}

inline bbool IsOutside(f32 x, f32 range) { return x <= 0.0f || x >= range; }

// The rest of a division. It is less than the range
inline f32 GetRest(f32 x, f32 range)
{
    f32 rest = x - range * DivideRoundDown(x, range);
    if (IsOutside(rest, range))
        rest = 0.0f;
    return rest;
}

f32 BaseCurveParams::GetValue(f32 x)
{
    x = x * m_inputScale + m_inputOffset;
    f32 difference = x - m_minInput;
    if (difference < 0.0f)
    {
        if (m_repeats)
        {
            f32 range = m_maxInput - m_minInput;
            x = m_maxInput - GetRest(-difference, range);
        }
        else
            x = m_minInput;
    }
    difference = m_maxInput - x;
    if (difference < 0.0f)
    {
        if (m_repeats)
        {
            f32 range = m_maxInput - m_minInput;
            x = m_minInput + GetRest(-difference, range);
        }
        else
            x = m_maxInput;
    }
    f32 value = Evaluate(x);
    value *= m_outputScale;
    value += m_outputOffset;
    if (m_isInverted)
        value = m_maxOutput - value;
    if (value < m_minOutput)
        value = m_minOutput;
    else if (value > m_maxOutput)
        value = m_maxOutput;
    return value;
}

f32 BaseCurveParams::Evaluate(f32 x) { return 0.0f; }

void LogisticParams::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void LogisticParams::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    BaseCurveParams::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

// Nothing calls it, so the game only has its constant. What it did is a guess
f32 LogisticParams::GetDoubleHeight() const { return 2.0f * m_height; }

static const f32 c_e = 2.71828175f;

f32 LogisticParams::Evaluate(f32 x)
{
    static f32 s_min = 1.0f / (1.0f + f32(pow(c_e, 6.0f)));
    static f32 s_max = 1.0f / (1.0f + f32(pow(c_e, -6.0f)));
    static f32 s_scale = 1.0f / (s_max - s_min);

    x *= 12.0f;
    x -= 6.0f;
    return s_scale * (m_height / (1.0f + f32(pow(c_e, -x)))) - s_min;
}

LogisticParams::LogisticParams() : m_height(1.0f) {}

}  // namespace engine
