#include "SoundModifiers.h"
#include "Engine.h"
#include "FloatMath.h"
#include "Serializer.h"
#include "SoundInstance.h"

namespace engine {

void SoundRadiusModifier::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundRadiusModifier::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SoundModifier::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_near);
    serializer.SerializeF32(NULL, m_far);
}

void SoundBoxModifier::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundBoxModifier::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SoundModifier::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_nearX);
    serializer.SerializeF32(NULL, m_farX);
    serializer.SerializeF32(NULL, m_nearY);
    serializer.SerializeF32(NULL, m_farY);
    serializer.SerializeS32(NULL, m_usesX);
    serializer.SerializeS32(NULL, m_usesY);
}

void SoundDepthModifier::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundDepthModifier::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SoundModifier::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_near);
    serializer.SerializeF32(NULL, m_far);
}

void SoundPanModifier::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundPanModifier::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SoundModifier::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_near);
    serializer.SerializeF32(NULL, m_far);
}

void SoundDopplerModifier::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundDopplerModifier::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SoundModifier::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_strength);
}

// 1 for near sounds, 0 for the ones that can't be heard any more
static inline f32 GetVolumeAt(f32 distance, const f32& near, const f32& far, const f32& low, const f32& high)
{
    f32 part = (distance - near) / (far - near);
    f32 volume = 1.0f - Clamp(part, low, high);
    return distance > near ? volume : 1.0f;
}

f32 SoundRadiusModifier::GetVolume(const SoundInstance* sound)
{
    f32 width = View::s_views[0][0]->GetArea().GetMax().m_x;
    f32 scaleX = 2.0f / width;
    f32 height = View::s_views[0][0]->GetArea().GetMax().m_y;
    f32 scaleY = 2.0f / height;
    f32 ratio = scaleX / scaleY;
    Vec3 position;
    View::s_views[0][0]->Project(sound->m_position, position);
    position.m_z = 0.0f;
    position.m_x = scaleX * position.m_x - 1.0f;
    position.m_y = scaleX * position.m_y / ratio - 1.0f;
    f32 distance = SquareRoot(position.GetSquaredLength());
    return GetVolumeAt(distance, m_near, m_far, 0.0f, 1.0f);
}

f32 SoundBoxModifier::GetVolume(const SoundInstance* sound)
{
    f32 width = View::s_views[0][0]->GetArea().GetMax().m_x;
    f32 scaleX = 2.0f / width;
    f32 height = View::s_views[0][0]->GetArea().GetMax().m_y;
    f32 scaleY = 2.0f / height;
    Vec3 position;
    View::s_views[0][0]->Project(sound->m_position, position);
    position.m_z = 0.0f;
    position.m_x = scaleX * position.m_x - 1.0f;
    position.m_y = scaleY * position.m_y - 1.0f;
    f32 x = 1.0f;
    f32 y = 1.0f;
    if (m_usesX)
        x = GetVolumeAt(AbsSingle(position.m_x), m_nearX, m_farX, 0.0f, 1.0f);
    if (m_usesY)
        y = GetVolumeAt(AbsSingle(position.m_y), m_nearY, m_farY, 0.0f, 1.0f);
    return x * y;
}

f32 SoundDepthModifier::GetVolume(const SoundInstance* sound)
{
    f32 distance = sound->m_position.m_z - sound->m_listenerPosition.m_z;
    return GetVolumeAt(AbsSingle(distance), m_near, m_far, 0.0f, 1.0f);
}

f32 SoundPanModifier::GetPan(const SoundInstance* sound)
{
    f32 width = View::s_views[0][0]->GetArea().GetMax().m_x;
    f32 scale = 2.0f / width;
    Vec3 position;
    View::s_views[0][0]->Project(sound->m_position, position);
    f32 x = position.m_x;
    x *= scale;
    x -= 1.0f;
    if (x >= m_far)
        return 1.0f;
    if (x <= -m_far)
        return -1.0f;
    if (x >= -m_near && x <= m_near)
        return 0.0f;
    if (x > m_near)
        return (x - m_near) / (m_far - m_near);
    return (x + m_near) / (m_far - m_near);
}

f32 SoundDopplerModifier::GetPitch(const SoundInstance* sound)
{
    Vec3 position = sound->m_position;
    Vec3 listener = sound->m_listenerPosition;
    Vec3 velocity = sound->m_velocity;
    Vec3 listenerVelocity = sound->m_listenerVelocity;
    Vec3 direction = position - listener;
    direction.Normalize();
    f32 listenerSpeed = Dot(listenerVelocity, direction);
    f32 speed = Dot(velocity, direction) - listenerSpeed;
    // Sound moves 343.2 meters in a second
    f32 pitch = 1.0f - speed * m_strength / 343.2f;
    return Clamp(pitch, 0.1f, 1.9f);
}

bbool SoundModifier::IsClass(u32 id) const { return id == c_id; }

}  // namespace engine
