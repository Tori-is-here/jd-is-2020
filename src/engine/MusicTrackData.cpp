#include "MusicTrackData.h"
#include "Serializer.h"

namespace engine {

void MusicTrackData::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTrackData::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_track, flags);
    serializer.SerializePath(NULL, m_path);
    serializer.SerializeF32(NULL, m_volume);
}

MusicTrackData::MusicTrackData() : m_volume(0.0f) {}

MusicTrackData::~MusicTrackData() {}

}  // namespace engine
