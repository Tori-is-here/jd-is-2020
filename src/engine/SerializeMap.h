#ifndef ENGINE_SERIALIZE_MAP_H
#define ENGINE_SERIALIZE_MAP_H

#include "Map.h"
#include "ObjectPath.h"
#include "Serializer.h"

namespace engine {

template <class K, class V>
void ObjectMemory::SetMap(Map<K, V>& x, u32 count)
{
    if (m_data)
    {
        if (count)
        {
            Align(4);
            x.SetStatic(m_data + m_position);
            m_position += count * sizeof(typename Map<K, V>::Node);
        }
        else
            x.SetStatic(NULL);
    }
}

// Values that have names
template <class V>
inline void SerializeMap(Serializer& serializer, Map<StringId, V>& x, u32 flags)
{
    if (serializer.IsDescribing())
    {
        if (serializer.BeginType(V::GetTypeName(), 0))
        {
            V value;
            value.Serialize(serializer, flags);
        }
        serializer.DescribeArray(NULL, 2, StringId::GetTypeName(), V::GetTypeName(), 0);
    }
    else
    {
        serializer.DescribeArray(NULL, 2, StringId::GetTypeName(), V::GetTypeName(), 0);
        if (serializer.m_reading)
        {
            u32 count;
            if (serializer.ReadCount(NULL, count))
            {
                StringId key;
                x.clear();
                serializer.m_memory.SetMap(x, count);
                for (u32 i = 0; i < count; ++i)
                {
                    if (serializer.BeginItem(NULL, i))
                    {
                        serializer.SerializeId("KEY", key);
                        V& value = x.Get(key);
                        if (serializer.BeginObject("VAL"))
                        {
                            value.Serialize(serializer, flags);
                            serializer.EndObject();
                        }
                        else
                            value.Serialize(serializer, flags);
                        serializer.EndObject();
                    }
                }
            }
        }
        else
        {
            u32 count = x.GetCount();
            serializer.WriteCount(NULL, count);
            if (count)
            {
                u32 i = 0;
                serializer.m_size.Add(count * sizeof(typename Map<StringId, V>::Node), 4);
                for (typename Map<StringId, V>::Iterator it = x.GetBegin(); it != x.GetEnd(); ++it)
                {
                    if (serializer.BeginItem(NULL, i))
                    {
                        StringId& key = (*it).m_first;
                        V& value = (*it).m_second;
                        serializer.SerializeId("KEY", key);
                        if (serializer.BeginObject("VAL"))
                        {
                            value.Serialize(serializer, flags);
                            serializer.EndObject();
                        }
                        serializer.EndObject();
                    }
                    ++i;
                }
            }
        }
    }
}

// Paths that have names
inline void SerializeMap(Serializer& serializer, Map<StringId, Path>& x)
{
    serializer.DescribeArray(NULL, 2, StringId::GetTypeName(), Path::GetTypeName(), 0);
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            StringId key;
            x.clear();
            serializer.m_memory.SetMap(x, count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeId("KEY", key);
                    serializer.SerializePath("VAL", x.Get(key));
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = x.GetCount();
        serializer.WriteCount(NULL, count);
        if (count)
        {
            u32 i = 0;
            serializer.m_size.Add(count * sizeof(Map<StringId, Path>::Node), 4);
            for (Map<StringId, Path>::Iterator it = x.GetBegin(); it != x.GetEnd(); ++it, ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    StringId& key = (*it).m_first;
                    Path& value = (*it).m_second;
                    serializer.SerializeId("KEY", key);
                    serializer.SerializePath("VAL", value);
                    serializer.EndObject();
                }
            }
        }
    }
}

// Paths that belong to other paths
inline void SerializeMap(Serializer& serializer, Map<ObjectPath, ObjectPath>& x)
{
    serializer.DescribeArray(NULL, 2, ObjectPath::GetTypeName(), ObjectPath::GetTypeName(), 0);
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            ObjectPath key;
            x.clear();
            serializer.m_memory.SetMap(x, count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeObjectPath("KEY", key);
                    serializer.SerializeObjectPath("VAL", x.Get(key));
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = x.GetCount();
        serializer.WriteCount(NULL, count);
        if (count)
        {
            u32 i = 0;
            serializer.m_size.Add(count * sizeof(Map<ObjectPath, ObjectPath>::Node), 4);
            for (Map<ObjectPath, ObjectPath>::Iterator it = x.GetBegin(); it != x.GetEnd(); ++it, ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    ObjectPath& key = (*it).m_first;
                    ObjectPath& value = (*it).m_second;
                    serializer.SerializeObjectPath("KEY", key);
                    serializer.SerializeObjectPath("VAL", value);
                    serializer.EndObject();
                }
            }
        }
    }
}

}  // namespace engine

#endif  // ENGINE_SERIALIZE_MAP_H