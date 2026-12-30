#include "CameraShakeConfig.h"

#include "FloatMath.h"

namespace engine {

static const f32 c_pi = 3.1415927f;

void CameraShakeCurveParams::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void CameraShakeCurveParams::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    BaseCurveParams::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_frequency);
    serializer.SerializeF32(NULL, m_height);
    serializer.SerializeF32(NULL, m_phase);
}

f32 CameraShakeCurveParams::Evaluate(f32 x)
{
    if (x < m_minInput || x > m_maxInput)
        return 0.0f;

    f32 weight = 1.0f;
    if (x < m_easeIn)
        weight = 0.5f * (1.0f + Cos(c_pi * (1.0f - x / m_easeIn)));
    else if (x > m_maxInput - m_easeOut)
        weight = 0.5f * (1.0f + Cos(c_pi * (1.0f - (m_maxInput - x) / m_easeOut)));
    return m_intensity * (weight * m_height) * Sin(m_frequency * (2.0f * c_pi * x) + m_phase);
}

void CameraShake::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void CameraShake::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    serializer.SerializeF32(NULL, m_intensity);
    serializer.SerializeF32(NULL, m_duration);
    serializer.SerializeF32(NULL, m_easeIn);
    serializer.SerializeF32(NULL, m_easeOut);
    SerializeMember(serializer, m_x, flags);
    SerializeMember(serializer, m_y, flags);
    SerializeMember(serializer, m_z, flags);
    if ((flags & 0x40) && !(serializer.m_flags & Serializer::Flag_Unk4))
        Check();
}

CameraShake::CameraShake() : m_intensity(1.0f), m_duration(0.0f), m_easeIn(0.0f), m_easeOut(0.0f), m_isValid(0) {}

void CameraShake::Check()
{
    if (!m_name.IsValid())
        return;
    if (m_intensity < 0.0f)
        return;
    if (m_duration < 0.0f)
        return;
    if (m_easeIn < 0.0f)
        return;
    if (m_easeOut < 0.0f)
        return;
    if (m_duration < m_easeIn + m_easeOut)
        return;
    m_x.Set(m_intensity, m_duration, m_easeIn, m_easeOut);
    m_y.Set(m_intensity, m_duration, m_easeIn, m_easeOut);
    m_z.Set(m_intensity, m_duration, m_easeIn, m_easeOut);
    m_isValid = 1;
}

void CameraShakeConfig_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_shakes, flags);
}

CameraShakeConfig_Template* CameraShakeConfig_Template::New()
{
    return new (MemoryId_Serializer) CameraShakeConfig_Template;
}

const char* CameraShake::GetTypeName() { return NULL; }

}  // namespace engine
