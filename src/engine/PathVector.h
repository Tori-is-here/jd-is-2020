#ifndef ENGINE_PATH_VECTOR_H
#define ENGINE_PATH_VECTOR_H

#include "Path.h"
#include "Serializer.h"
#include "Vector.h"

namespace engine {

// The names of files
inline void SerializePaths(Serializer& serializer, Vector<Path>& x)
{
    static char s_writtenName[] = "VAL";
    static char s_readName[] = "VAL";
    static char s_type[] = "Path";
    serializer.DescribeArray(NULL, 1, s_type, 0, 0);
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
                    serializer.SerializePath(s_readName, x[i]);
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
            serializer.m_size.Add(count * sizeof(Path), 4);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializePath(s_writtenName, x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
}

}  // namespace engine

#endif  // ENGINE_PATH_VECTOR_H
