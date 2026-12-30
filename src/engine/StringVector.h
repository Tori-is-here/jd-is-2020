#ifndef ENGINE_STRING_VECTOR_H
#define ENGINE_STRING_VECTOR_H

#include "Serializer.h"
#include "String8.h"
#include "Vector.h"

namespace engine {

inline void SerializeStrings(Serializer& serializer, Vector<String8>& x)
{
    serializer.DescribeArray(NULL, 1, "String", 0, 0);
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
                    serializer.SerializeString("VAL", x[i]);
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
            serializer.m_size.Add(count * sizeof(String8), 4);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeString("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
}

}  // namespace engine

#endif  // ENGINE_STRING_VECTOR_H
