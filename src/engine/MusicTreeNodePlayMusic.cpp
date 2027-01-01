#include "MusicTreeNodePlayMusic.h"

namespace engine {

void MusicTreeNodePlayMusic::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeNodePlayMusic::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void MusicTreeNodePlayMusic::MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result)
{
    Super::MakeResult(time, inputs, result);
    MusicTreePart part;
    part.m_part = GetTemplate()->m_part;
    result.m_part = part;
    result.m_isFinished = 1;
}

void MusicTreeNodePlayMusic_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeNodePlayMusic_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_part);
}

}  // namespace engine
