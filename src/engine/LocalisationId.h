#ifndef ENGINE_LOCALISATION_ID_H
#define ENGINE_LOCALISATION_ID_H

#include "Serializer.h"
#include "Vector.h"

namespace engine {

// Stands for a text that is different in each language
struct LocalisationId {
    LocalisationId() : m_value(-1) {}

    u32 m_value;
};

inline void SerializeLocalisationIds(Serializer& serializer, Vector<LocalisationId>& x)
{
    serializer.DescribeArray(NULL, 1, "LocalisationId", 0, 0);
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            serializer.m_memory.SetVector(x, count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.UnkA0("VAL", x[i].m_value);
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = u32(x.size());
        serializer.WriteCount(NULL, count);
        if (count)
        {
            serializer.m_size.Add(count * sizeof(LocalisationId), 4);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.UnkA0("VAL", x[i].m_value);
                    serializer.EndObject();
                }
            }
        }
    }
}

}  // namespace engine

#endif  // ENGINE_LOCALISATION_ID_H
