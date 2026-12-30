#include "AnimationClip.h"

#include "Serializer.h"

namespace engine {

ClipPlayer* AnimationClip::CreatePlayer() { return new (MemoryId_Sequence) AnimationClipPlayer(this); }

void AnimationClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimationClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_name);
    serializer.SerializeS32(NULL, m_isLooped);
    serializer.SerializeF32(NULL, m_speed);
    serializer.SerializeS32(NULL, m_firstFrame);
}

AnimationClip::AnimationClip()
{
    m_name = "";
    m_isLooped = 1;
    m_speed = 1.0f;
    m_firstFrame = 0;
}

}  // namespace engine
