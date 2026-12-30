#include "Clip.h"

#include "Serializer.h"

namespace engine {

void ClipWithActor::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ClipWithActor::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Clip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
    {
        // Not used in this version
        ObjectPath path;
        serializer.SerializeObjectPath(NULL, path);
    }
    serializer.EndCondition();
    // Not used in this version
    Vector<ObjectPath> paths;
    SerializePaths(serializer, paths);
    SerializeNumbers(serializer, m_actors);
}


}  // namespace engine
