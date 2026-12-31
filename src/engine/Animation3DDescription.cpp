#include "Animation3D.h"

#include "ResourceKey.h"
#include "Resources.h"
#include "Serializer.h"
#include "Texture.h"

namespace engine {

void Animation3DDescription::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Animation3DDescription::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    serializer.SerializePath(NULL, m_path);
    serializer.SerializeF32(NULL, m_speed);
    serializer.SerializeS32(NULL, m_isLooped);
    serializer.SerializeS32(NULL, m_isReversed);
    serializer.SerializeS32(NULL, m_unk2C);
    serializer.SerializeS32(NULL, m_unk30);
    serializer.SerializeF32(NULL, m_unk20);
    serializer.SerializeS32(NULL, m_unk34);
}

bbool Animation3DDescription::Load(String8& missing)
{
    TextureReference reference = Singleton<Resources>::s_instance->FindReference(ResourceKey(m_path), ResourceType_Animation3D);
    const Texture* resource = reference.Get();
    if (!resource)
        return 0;
    if (!resource || !resource->GetModelData())
        return 0;
    m_start = 0.0f;
    const Animation3D* animation = static_cast<const Animation3D*>(resource->GetModelData());
    m_end = f32(animation->GetFrameCount()) / f32(animation->GetFrameRate());
    m_animation = reference;
    return 1;
}

Animation3D* Animation3DDescription::GetAnimation() const { return static_cast<Animation3D*>(m_animation.Get()->GetModelData()); }

f32 Animation3DDescription::GetFrameRate() const
{
    const Animation3D* animation = static_cast<const Animation3D*>(m_animation.Get()->GetModelData());
    return animation ? f32(animation->GetFrameRate()) : 0.0f;
}

}  // namespace engine
